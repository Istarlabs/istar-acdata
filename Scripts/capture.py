#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Pascal Klose
# SPDX-License-Identifier: LGPL-3.0-or-later
"""Record what Assetto Corsa Competizione (or Assetto Corsa) shares, to check the layout against the real game.

    python3 Scripts/capture.py setup [--game acc|ac] [--port 9000 --password asd --apply]
    python3 Scripts/capture.py shm [--game acc|ac|evo] [--out FILE] [--rate 100]
    python3 Scripts/capture.py broadcast [--port 9000] [--password asd] [--out FILE]
    python3 Scripts/capture.py --read FILE

setup      Finds the game, its Proton prefix and broadcasting.json, says what is missing for each of the two channels
           and prints the Steam launch option for the shared memory bridge. With --apply it writes the broadcasting
           settings given (the game closed: it reads the file at start).
shm        Records the shared memory pages under /dev/shm (needs simshmbridge running, see setup) whenever a page's
           packetId changes, and shows a few fields live - rpm at offset 588 both as int and as float, so the
           capture settles which one the game writes.
broadcast  Registers with ACC's broadcasting API, records every datagram it sends, unregisters on Ctrl+C.

Stop recording with Ctrl+C. Both capture files are records, repeated until the end (all little endian):
    double  seconds since the start of the capture
    uint8   source: 0 physics, 1 graphics, 2 static (shm) - 255 for a broadcasting datagram
    uint32  length
    bytes   exactly as read (nothing parsed, nothing dropped)
"""

import argparse
import json
import re
import socket
import struct
import sys
import time
from collections import Counter
from datetime import datetime
from pathlib import Path

RECORD = struct.Struct("<dBI")
BROADCAST_SOURCE = 255
PAGES = ("physics", "graphics", "static")
SHM = Path("/dev/shm")
PREFIXES = {"acc": "acpmf_", "ac": "acpmf_", "evo": "acevo_pmf_"}
APP_IDS = {"acc": 805550, "ac": 244210}
GAME_FOLDERS = {"acc": "Assetto Corsa Competizione", "ac": "assettocorsa"}
BRIDGE_REPOSITORY = "https://github.com/Spacefreak18/simshmbridge"

# Broadcasting message types (protocol 4) - only for the live counter; an unknown type is shown as a number.
MESSAGE_NAMES = {1: "registration", 2: "realtime", 3: "car", 4: "entrylist", 5: "track", 6: "entrylistcar", 7: "event"}


# --- finding the game ------------------------------------------------------------------------------------------------

def steam_libraries() -> list[Path]:
    """Every Steam library folder named in libraryfolders.vdf, the main one first."""
    libraries = []

    for root in (Path.home() / ".local/share/Steam", Path.home() / ".steam/steam",
                 Path.home() / ".var/app/com.valvesoftware.Steam/.local/share/Steam"):
        vdf = root / "steamapps/libraryfolders.vdf"

        if vdf.is_file():
            for path in re.findall(r'"path"\s+"([^"]+)"', vdf.read_text(errors="replace")):
                library = Path(path)

                if library not in libraries:
                    libraries.append(library)

    return libraries


def find_install(game: str) -> tuple[Path | None, Path | None]:
    """The game's install folder and its Proton prefix, each None when not found."""
    install, prefix = None, None

    for library in steam_libraries():
        candidate = library / "steamapps/common" / GAME_FOLDERS[game]
        compat = library / "steamapps/compatdata" / str(APP_IDS[game]) / "pfx"

        if install is None and candidate.is_dir():
            install = candidate

        if prefix is None and compat.is_dir():
            prefix = compat

    return install, prefix


def find_proton(game: str) -> Path | None:
    """The Proton the game is set to in Steam (the bridge needs the game's wineserver), else Experimental, else the
    highest version found."""
    for root in (Path.home() / ".local/share/Steam", Path.home() / ".steam/steam",
                 Path.home() / ".var/app/com.valvesoftware.Steam/.local/share/Steam"):
        config = root / "config/config.vdf"
        match = config.is_file() and re.search(rf'"{APP_IDS[game]}"\s*{{\s*"name"\s+"([^"]+)"',
                                               config.read_text(errors="replace"))

        if match:
            for folder in (root / "compatibilitytools.d", *(library / "steamapps/common" for library in steam_libraries())):
                if (folder / match[1] / "proton").is_file():
                    return folder / match[1] / "proton"

    protons = [path.parent for library in steam_libraries()
               for path in (library / "steamapps/common").glob("Proton*/proton")]

    for proton in protons:
        if proton.name == "Proton - Experimental":
            return proton / "proton"

    return max(protons, key=lambda path: path.name) / "proton" if protons else None


def broadcasting_json(prefix: Path) -> Path:
    return prefix / "drive_c/users/steamuser/Documents/Assetto Corsa Competizione/Config/broadcasting.json"


def read_json(path: Path) -> tuple[dict, str]:
    """ACC writes its configuration as UTF-16 with a byte order mark; accept UTF-8 as well, and say which it was."""
    raw = path.read_bytes()

    if raw.startswith((b"\xff\xfe", b"\xfe\xff")):
        encoding = "utf-16"
    elif b"\x00" in raw[:8]:
        encoding = "utf-16-le"
    else:
        encoding = "utf-8-sig"

    return json.loads(raw.decode(encoding)), encoding


def write_json(path: Path, settings: dict, encoding: str) -> None:
    text = json.dumps(settings, indent=4)
    path.write_bytes(text.encode("utf-16") if encoding.startswith("utf-16") else text.encode("utf-8"))


def setup(arguments) -> int:
    game = arguments.game
    install, prefix = find_install(game)
    print(f"Game:           {install or 'not installed (Steam app ' + str(APP_IDS[game]) + ')'}")
    print(f"Proton prefix:  {prefix or 'none yet - start the game once'}")

    if game == "acc":
        print("\nBroadcasting API (UDP, no bridge needed)")

        if prefix is None:
            print("  broadcasting.json appears once the game has started once.")
        else:
            path = broadcasting_json(prefix)

            if not path.is_file():
                print(f"  {path} does not exist yet - start the game once.")
            else:
                settings, encoding = read_json(path)
                print(f"  {path} ({encoding})")
                print(f"  {json.dumps(settings)}")

                wanted = {"updListenerPort": arguments.port, "connectionPassword": arguments.password}
                changes = {key: value for key, value in wanted.items() if value is not None and settings.get(key) != value}

                if settings.get("updListenerPort", 0) in (0, None) and not changes:
                    print("  The port is 0: the API is off. Set one: setup --port 9000 --password asd --apply")

                if changes and arguments.apply:
                    settings.update(changes)
                    write_json(path, settings, encoding)
                    print(f"  written: {changes} - takes effect at the next start of the game")
                elif changes:
                    print(f"  would change {changes} - add --apply (with the game closed)")

    print("\nShared memory (needs simshmbridge in the game's prefix)")
    bridge = Path(arguments.bridge).expanduser()
    built = (bridge / "assets/acbridge.exe").is_file() and (bridge / "assets/acshm").is_file()
    print(f"  simshmbridge: {bridge} {'(built)' if built else '(not built)'}")

    if not built:
        print(f"  git clone --recursive {BRIDGE_REPOSITORY} {bridge}")
        print(f"  make -C {bridge} -f Makefile.ac            # needs mingw-w64-gcc")

    print(f"  1. Before the game, in a terminal of its own: {bridge}/assets/acshm   (q to quit)")
    proton = find_proton(game)
    print("  2. Steam > the game > Properties > Launch options (the Proton the game runs with):")
    print(f'     %command% & sleep 5 && "{proton or "/path/to/Proton/proton"}" run {bridge}/assets/acbridge.exe')
    print(f"  3. While driving: ls -l {SHM}/{PREFIXES[game]}*  - then: python3 Scripts/capture.py shm")

    return 0


# --- shared memory ---------------------------------------------------------------------------------------------------

def utf16(data: bytes, offset: int, characters: int) -> str:
    return data[offset:offset + characters * 2].decode("utf-16-le", errors="replace").split("\x00", 1)[0]


def describe(page: str, data: bytes) -> str:
    """A few fields at the offsets the library uses, for the live line. Physics 588 is shown both ways on purpose."""
    def field(fmt: str, offset: int):
        return struct.unpack_from(fmt, data, offset)[0] if len(data) >= offset + struct.calcsize(fmt) else None

    if page == "physics":
        return (f"gas {field('<f', 4):.2f} brake {field('<f', 8):.2f} gear {field('<i', 16)} rpm {field('<i', 20)} "
                f"{field('<f', 28):.0f} km/h | @588 int {field('<i', 588)} float {field('<f', 588):.6g}")

    if page == "graphics":
        return f"status {field('<i', 4)} session {field('<i', 8)} laps {field('<i', 132)} lap {field('<i', 140)} ms"

    return (f"sm {utf16(data, 0, 15)!r} ac {utf16(data, 30, 15)!r} car {utf16(data, 68, 33)!r} "
            f"track {utf16(data, 134, 33)!r} maxRpm {field('<i', 412)}")


def record_shm(arguments, out: Path) -> None:
    prefix = PREFIXES[arguments.game]
    paths = [SHM / f"{prefix}{page}" for page in PAGES]
    missing = [str(path) for path in paths if not path.is_file()]

    if missing:
        print(f"Missing: {', '.join(missing)}\nIs the bridge running? See: python3 Scripts/capture.py setup")
        return

    out.parent.mkdir(parents=True, exist_ok=True)
    print(f"Reading {SHM}/{prefix}* at {arguments.rate}/s, writing {out} - Ctrl+C to stop.")

    last: dict[str, bytes] = {}
    counts = Counter()
    start = time.monotonic()
    last_report = 0.0
    interval = 1.0 / arguments.rate

    with out.open("wb") as handle:
        try:
            while True:
                now = time.monotonic()

                for source, (page, path) in enumerate(zip(PAGES, paths)):
                    data = path.read_bytes()
                    # Physics and graphics count their updates in packetId; the static page has none.
                    key = data[:4] if page != "static" else data

                    if last.get(page) != key:
                        last[page] = key
                        handle.write(RECORD.pack(now - start, source, len(data)) + data)
                        counts[page] += 1

                if now - last_report >= 1:
                    last_report = now
                    print(f"{now - start:6.0f}s  " + "  ".join(f"{page}={counts[page]}" for page in PAGES))
                    print(f"        {describe('physics', paths[0].read_bytes())}")

                time.sleep(max(0.0, interval - (time.monotonic() - now)))
        except KeyboardInterrupt:
            pass

    print(f"\nStopped after {time.monotonic() - start:.0f}s -> {out}")
    print(f"  {dict(counts)}")


# --- broadcasting ----------------------------------------------------------------------------------------------------

def text_field(value: str) -> bytes:
    encoded = value.encode("utf-8")
    return struct.pack("<H", len(encoded)) + encoded


def broadcast_settings(arguments) -> tuple[int, str, str]:
    """The port and passwords: given on the command line, else from broadcasting.json, else ACC's usual ones."""
    port, password, command = arguments.port, arguments.password, arguments.command_password
    _, prefix = find_install("acc")

    if prefix is not None and broadcasting_json(prefix).is_file():
        settings, _ = read_json(broadcasting_json(prefix))
        port = port or settings.get("updListenerPort")
        password = password if password is not None else settings.get("connectionPassword")
        command = command if command is not None else settings.get("commandPassword")

    return port or 9000, password if password is not None else "asd", command or ""


def record_broadcast(arguments, out: Path) -> None:
    port, password, command = broadcast_settings(arguments)
    target = (arguments.host, port)
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.settimeout(1.0)

    # Protocol 4, as Kunos' SDK: type 1, version, name, connection password, update interval in ms, command password.
    sock.sendto(b"\x01\x04" + text_field("istar-acdata capture") + text_field(password)
                + struct.pack("<i", arguments.interval) + text_field(command), target)

    out.parent.mkdir(parents=True, exist_ok=True)
    print(f"Registered with ACC at {target[0]}:{port}, writing {out} - Ctrl+C to stop.")

    counts, sizes = Counter(), {}
    connection_id = None
    start = time.monotonic()
    last_report = start

    with out.open("wb") as handle:
        try:
            while True:
                try:
                    datagram, _ = sock.recvfrom(65535)
                except socket.timeout:
                    if connection_id is None:
                        print("  ...no answer - is ACC running, and the port in broadcasting.json not 0?", end="\r")
                    continue
                except ConnectionRefusedError:
                    print("  ...refused - nothing listens on that port (ACC not running, or another port)", end="\r")
                    time.sleep(1)
                    continue

                now = time.monotonic()
                handle.write(RECORD.pack(now - start, BROADCAST_SOURCE, len(datagram)) + datagram)
                kind = datagram[0] if datagram else -1
                counts[kind] += 1
                sizes.setdefault(kind, set()).add(len(datagram))

                if kind == 1 and len(datagram) >= 9:
                    connection_id, success, writable = struct.unpack_from("<iBB", datagram, 1)
                    error = datagram[9:9 + struct.unpack_from("<H", datagram, 7)[0]].decode("utf-8", "replace")
                    print(f"Registration: id {connection_id}, success {success}, writable {writable} {error!r}")

                    for request in (10, 11):  # entry list, track data
                        sock.sendto(struct.pack("<Bi", request, connection_id), target)

                if now - last_report >= 5:
                    last_report = now
                    print(f"{now - start:6.0f}s  " + ", ".join(f"{name(k)}={n}" for k, n in sorted(counts.items())))
        except KeyboardInterrupt:
            pass
        finally:
            if connection_id is not None:
                sock.sendto(struct.pack("<Bi", 9, connection_id), target)

    print(f"\nStopped after {time.monotonic() - start:.0f}s -> {out}")
    for kind in sorted(counts):
        print(f"  {name(kind):13} {counts[kind]:8}  sizes {sorted(sizes[kind])[:12]}")


def name(kind: int) -> str:
    return MESSAGE_NAMES.get(kind, f"type{kind}")


# --- reading a capture -----------------------------------------------------------------------------------------------

def read(path: Path) -> None:
    data = path.read_bytes()
    offset, seconds = 0, 0.0
    counts, sizes, latest = Counter(), {}, {}

    while offset + RECORD.size <= len(data):
        seconds, source, length = RECORD.unpack_from(data, offset)
        offset += RECORD.size
        payload = data[offset:offset + length]
        offset += length

        label = name(payload[0] if payload else -1) if source == BROADCAST_SOURCE else PAGES[source]
        counts[label] += 1
        sizes.setdefault(label, set()).add(length)
        latest[label] = payload

    print(f"{path}: {sum(counts.values())} records over {seconds:.0f}s")

    for label in counts:
        print(f"  {label:13} {counts[label]:8}  sizes {sorted(sizes[label])[:12]}")

    for page in PAGES:
        if page in latest:
            print(f"  last {page}: {describe(page, latest[page])}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--read", type=Path, metavar="FILE", help="summarize a capture instead of recording")
    commands = parser.add_subparsers(dest="command")

    setup_command = commands.add_parser("setup", help="find the game and say what is missing")
    setup_command.add_argument("--game", choices=("acc", "ac"), default="acc")
    setup_command.add_argument("--port", type=int, help="broadcasting.json: updListenerPort")
    setup_command.add_argument("--password", help="broadcasting.json: connectionPassword")
    setup_command.add_argument("--apply", action="store_true", help="write broadcasting.json")
    setup_command.add_argument("--bridge", default="~/dev/tools/simshmbridge", help="where simshmbridge is (to be) built")

    shm = commands.add_parser("shm", help="record the shared memory pages")
    shm.add_argument("--game", choices=tuple(PREFIXES), default="acc")
    shm.add_argument("--rate", type=int, default=100, help="reads per second")
    shm.add_argument("--out", type=Path)

    broadcast = commands.add_parser("broadcast", help="record ACC's broadcasting API")
    broadcast.add_argument("--host", default="127.0.0.1")
    broadcast.add_argument("--port", type=int, help="default: broadcasting.json, else 9000")
    broadcast.add_argument("--password", help="default: broadcasting.json, else asd")
    broadcast.add_argument("--command-password")
    broadcast.add_argument("--interval", type=int, default=250, help="realtime updates every N ms")
    broadcast.add_argument("--out", type=Path)

    arguments = parser.parse_args()

    if arguments.read:
        read(arguments.read)
        return 0

    if arguments.command == "setup":
        return setup(arguments)

    if arguments.command not in ("shm", "broadcast"):
        parser.print_help()
        return 2

    suffix = {"shm": ".acshm", "broadcast": ".accbc"}[arguments.command]
    out = arguments.out or Path(__file__).resolve().parent.parent / "captures" / (
        datetime.now().strftime("%Y%m%d-%H%M%S") + suffix)

    if arguments.command == "shm":
        record_shm(arguments, out)
    else:
        record_broadcast(arguments, out)

    return 0


if __name__ == "__main__":
    sys.exit(main())
