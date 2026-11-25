#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Pascal Klose
# SPDX-License-Identifier: LGPL-3.0-or-later
"""Checks capture.py without the game: a fake /dev/shm, a fake ACC on UDP, and broadcasting.json in UTF-16.

    python3 Scripts/capture.test.py
"""

import importlib.util
import io
import signal
import socket
import struct
import sys
import tempfile
import threading
from argparse import Namespace
from contextlib import redirect_stdout
from pathlib import Path

spec = importlib.util.spec_from_file_location("capture", Path(__file__).with_name("capture.py"))
capture = importlib.util.module_from_spec(spec)
spec.loader.exec_module(capture)


def stop_after(seconds: float) -> None:
    """Ctrl+C after a while, as the user would."""
    signal.signal(signal.SIGALRM, lambda *_: (_ for _ in ()).throw(KeyboardInterrupt()))
    signal.setitimer(signal.ITIMER_REAL, seconds)


def check_json(folder: Path) -> None:
    path = folder / "broadcasting.json"
    path.write_bytes('{"updListenerPort": 0, "connectionPassword": "", "commandPassword": ""}'.encode("utf-16"))

    settings, encoding = capture.read_json(path)
    assert settings["updListenerPort"] == 0 and encoding == "utf-16", (settings, encoding)

    settings["updListenerPort"] = 9000
    capture.write_json(path, settings, encoding)
    assert path.read_bytes().startswith(b"\xff\xfe"), "stays UTF-16 with its byte order mark"
    assert capture.read_json(path)[0]["updListenerPort"] == 9000


def check_shm(folder: Path) -> None:
    capture.SHM = folder
    physics = bytearray(2048)
    # packetId, gas, brake, fuel, gear, rpm, steerAngle, speedKmh
    struct.pack_into("<ifffiiff", physics, 0, 1, 0.5, 0.0, 0.0, 4, 7350, 0.0, 0.0)
    struct.pack_into("<i", physics, 588, 8650)

    for page in capture.PAGES:
        (folder / f"acpmf_{page}").write_bytes(bytes(physics) if page == "physics" else bytes(2048))

    out = folder / "test.acshm"
    stop_after(1.3)
    output = io.StringIO()

    with redirect_stdout(output):
        capture.record_shm(Namespace(game="acc", rate=50), out)
        capture.read(out)

    text = output.getvalue()
    assert "@588 int 8650" in text, text
    assert "rpm 7350" in text and "gear 4" in text, text
    # The pages did not change, so each was recorded once.
    assert "physics=1" in text and "graphics=1" in text and "static=1" in text, text


def fake_acc(server: socket.socket, received: list) -> None:
    """Answers a registration as ACC does, sends one car update, then records the requests that follow."""
    data, client = server.recvfrom(65535)
    received.append(data)
    message = b"error"
    server.sendto(struct.pack("<BiBBH", 1, 42, 1, 1, len(message)) + message, client)
    server.sendto(bytes([3]) + bytes(40), client)

    server.settimeout(2)

    try:
        while True:
            received.append(server.recvfrom(65535)[0])
    except (socket.timeout, OSError):
        pass


def check_broadcast(folder: Path) -> None:
    server = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    server.bind(("127.0.0.1", 0))
    received: list[bytes] = []
    thread = threading.Thread(target=fake_acc, args=(server, received), daemon=True)
    thread.start()

    out = folder / "test.accbc"
    arguments = Namespace(host="127.0.0.1", port=server.getsockname()[1], password="asd", command_password="",
                          interval=250)
    stop_after(1.5)
    output = io.StringIO()

    with redirect_stdout(output):
        capture.record_broadcast(arguments, out)
        capture.read(out)

    thread.join(3)
    text = output.getvalue()
    registration = received[0]
    assert registration[:2] == b"\x01\x04", registration
    assert b"asd" in registration and struct.pack("<i", 250) in registration, registration
    assert struct.pack("<Bi", 10, 42) in received and struct.pack("<Bi", 11, 42) in received, received
    assert struct.pack("<Bi", 9, 42) in received, "unregisters when stopped"
    assert "id 42, success 1" in text, text
    assert "registration" in text and "car" in text, text


def main() -> int:
    with tempfile.TemporaryDirectory() as directory:
        folder = Path(directory)
        check_json(folder)
        check_shm(folder)
        check_broadcast(folder)

    print("capture.py: all checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
