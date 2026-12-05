# istar-acdata

A Qt 6 library that reads the shared memory of **Assetto Corsa**, **Assetto Corsa Competizione** and **Assetto Corsa
EVO**: the three pages
the games write while they run - physics (pedals, rpm, gear, tyres, force feedback, the FFB vibrations), graphics
(timing, session, flags, the car's electronics) and static (car, track, max rpm) - as plain structs, with the names of
the games' numbers in English and ACC's car table (max steering angle and max rpm per car). For Assetto Corsa it also
reads the UDP remote telemetry (port 9996), which needs no bridge under Linux.

It parses bytes. It does not open, map or send anything (the application owns that); the only thing it writes is the
12-byte request the UDP protocol starts with.

## Using it

As a git submodule, added with CMake:

```bash
git submodule add https://github.com/Istarlabs/istar-acdata.git external/istar-acdata
```

```cmake
add_subdirectory(external/istar-acdata)
target_link_libraries(your-app PRIVATE IstarAcData::AcData)
```

It needs Qt 6.8 or newer (Core only) and a C++23 compiler. Fedora: `sudo dnf install cmake gcc-c++ qt6-qtbase-devel`.

```cpp
#include "acdata/cars.h"
#include "acdata/parser.h"

using namespace AcData;

// Under Linux, with a bridge running in the game's Proton prefix (see below).
QFile file(QStringLiteral("/dev/shm/%1").arg(QLatin1StringView(PhysicsPageName)));
file.open(QIODevice::ReadOnly);
const uchar* bytes = file.map(0, file.size());

const auto physics = parsePhysics(QByteArrayView(bytes, file.size()), Game::AssettoCorsaCompetizione);

if (!physics)
{
    qWarning() << physics.error().message();
    return;
}

qInfo() << physics->speedKmh << "km/h, gear" << physics->gear - 1 << "FFB" << physics->finalFF;

// The static page (read the same way from acpmf_static) says which car it is; the table says how far its wheel turns.
const auto staticInfo = parseStaticInfo(staticBytes, Game::AssettoCorsaCompetizione);

if (const auto car = staticInfo ? accCar(text(staticInfo->carModel)) : std::nullopt)
{
    qInfo() << car->name << car->maxSteeringAngle << "degrees";
}
```

`packetId` changes with every update: the same id twice means nothing new. The graphics page's `status` is
`Status::Live` while the player drives.

Which game is running is the application's to know (the process, or the user's choice): the graphics pages of the two
games differ (`parseAccGraphics`, `parseAcGraphics`), and Assetto Corsa writes only the first part of the physics and
static pages.

## Assetto Corsa over UDP

Assetto Corsa (not ACC) also answers on UDP port 9996, with less than the shared memory but without any bridge:

```cpp
#include "acdata/remotetelemetry.h"

QUdpSocket socket;
socket.writeDatagram(handshaker(Operation::Handshake), QHostAddress::LocalHost, RemoteTelemetryPort);
// The game answers with a HandshakerResponse (car, driver, track); then subscribe:
socket.writeDatagram(handshaker(Operation::SubscribeUpdate), QHostAddress::LocalHost, RemoteTelemetryPort);

// For every datagram that arrives:
const auto reply = parseRemoteTelemetry(datagram);

if (const auto* car = reply ? std::get_if<RtCarInfo>(&*reply) : nullptr)
{
    qInfo() << car->speedKmh << "km/h, rpm" << car->engineRpm;
}

// When done:
socket.writeDatagram(handshaker(Operation::Dismiss), QHostAddress::LocalHost, RemoteTelemetryPort);
```

`Operation::SubscribeSpot` sends an `RtLap` of every car at the end of its lap instead. The layout follows the
community "AC Remote Telemetry Documentation" (no official one exists), cross-checked against
[rickwest/ac-remote-telemetry-client](https://github.com/rickwest/ac-remote-telemetry-client) and
[Egocentrix/AC-UDP-Connection](https://github.com/Egocentrix/AC-UDP-Connection).

## ACC's broadcasting API

ACC sends the session, every car's position, laps and lap times, and events such as a completed lap over UDP to an
application that registers (`broadcasting.h`, protocol version 4). The port and the passwords are the player's, in
`Documents/Assetto Corsa Competizione/Config/broadcasting.json`:

```cpp
#include "acdata/broadcasting.h"

using namespace AcData::Broadcasting;

socket.writeDatagram(registerApplication(u"My app", connectionPassword, 250, commandPassword), accHost, DefaultPort);

// For every datagram that arrives:
const auto message = parseMessage(datagram);

if (const auto* result = message ? std::get_if<RegistrationResult>(&*message) : nullptr)
{
    socket.writeDatagram(requestEntryList(result->connectionId), accHost, DefaultPort);
}
else if (const auto* car = message ? std::get_if<RealtimeCarUpdate>(&*message) : nullptr)
{
    qInfo() << "car" << car->carIndex << "P" << car->position << car->lastLap.lapTimeMs << "ms";
}

// When done:
socket.writeDatagram(unregisterApplication(connectionId), accHost, DefaultPort);
```

The layout follows Kunos' ksBroadcastingNetwork SDK (in the game's `sdk/broadcasting`), cross-checked against
[prule/acc-messages](https://github.com/prule/acc-messages)' Kaitai description and
[toonknapen/accbroadcastingsdk](https://github.com/toonknapen/accbroadcastingsdk). The camera, HUD and replay
commands are not covered.

## Assetto Corsa EVO

EVO (from version 0.6) writes `acevo_pmf_physics`, `acevo_pmf_graphics` and `acevo_pmf_static`. The physics page is
ACC's layout (`parsePhysics(page, Game::AssettoCorsaEvo)`; three fields mean something else, see `Physics`), the other
two are EVO's own (`evo.h`: `parseEvoGraphics`, `parseEvoStaticInfo`) - among them the steering wheel's rotation in
degrees, the shift-light hints and the FFB strength. Kunos' own documentation could not be read for this library; the
layout follows [dSyncro/acevo-shared-memory](https://github.com/dSyncro/acevo-shared-memory) (MIT), cross-checked
against [live-telemetry-evo](https://github.com/albertowd/live-telemetry-evo) and
[py-acevo](https://github.com/ooocheckitout/py-acevo). The game is in early access, so the layout may still change.

## Under Linux

The games run in Proton, and their shared memory stays inside Wine. A bridge in the same Wine prefix makes it a file:
[simshmbridge](https://github.com/Spacefreak18/simshmbridge) maps `acpmf_physics`, `acpmf_graphics` and `acpmf_static`
to `/dev/shm/acpmf_*` (2048 bytes each; the library reads what it needs and ignores the rest).

`Scripts/capture.py` (plain Python, no dependencies) sets this up and records what the game shares:

```bash
python3 Scripts/capture.py setup            # finds the game, its prefix, broadcasting.json; prints the bridge steps
python3 Scripts/capture.py shm              # records /dev/shm/acpmf_* while driving
python3 Scripts/capture.py broadcast        # registers with ACC's broadcasting API and records what it sends
python3 Scripts/capture.py --read captures/FILE
```

Captures go to `captures/` (not committed). `python3 Scripts/capture.test.py` checks the script without the game.

## Building on its own

```bash
cmake -B build && cmake --build build && ctest --test-dir build
```

The tests are built when the library is the top-level project (`ISTAR_ACDATA_TESTS`), not when an application adds
it. The `Scripts/` files are the maintainer's shims into a shared tool checkout; plain CMake is all a user needs.

## The format

The layout follows Kunos' "ACC Shared Memory Documentation" (v1.8.12, 2022), cross-checked against
[mdjarv/assettocorsasharedmemory](https://github.com/mdjarv/assettocorsasharedmemory) (Assetto Corsa),
acc_shared_memory_rs and [simapi](https://github.com/Spacefreak18/simapi). Where they disagree, the field says so in
`src/acdata/pages.h`. The [wiki of this repository](https://github.com/Istarlabs/istar-acdata/wiki) describes every
page field by field. **ACC's pages are checked against a recording of ACC 1.9**; Assetto Corsa, EVO and the two UDP
interfaces have not been checked against the running games yet.

## Licence

LGPL-3.0-or-later (`LICENSES/LGPL-3.0-or-later.txt`, which builds on `LICENSES/GPL-3.0-or-later.txt`): any application
may use the library, also one under another licence; changes to the library itself stay open.

A sibling of [istar-f1data](https://github.com/Istarlabs/istar-f1data) and
[istar-truckdata](https://github.com/Istarlabs/istar-truckdata); meant for
[istar-wheelstar](https://github.com/Istarlabs/istar-wheelstar).
