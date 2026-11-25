// SPDX-FileCopyrightText: 2026 Pascal Klose
// SPDX-License-Identifier: LGPL-3.0-or-later

#pragma once

#include "acdata/pages.h"
#include "acdata/parser.h"

#include <QByteArray>
#include <QByteArrayView>

#include <expected>
#include <variant>

/// Assetto Corsa's UDP remote telemetry: the client sends a handshaker to port 9996, the game answers with a
/// HandshakerResponse, and after a subscription sends RtCarInfo every physics step or RtLap at the end of a lap.
///
/// No official Kunos documentation exists; the layout follows the community "AC Remote Telemetry Documentation",
/// which gives neither padding nor string encoding. C's natural alignment and UTF-16 wchar_t text give exactly the
/// datagram sizes existing clients tell the replies apart by (408, 328, 212 bytes). The structs are the layout, as in
/// pages.h. ACC does not answer on this port.
namespace AcData
{
    inline constexpr quint16 RemoteTelemetryPort = 9996;

    enum class Operation : qint32
    {
        /// Start: the game answers with a HandshakerResponse.
        Handshake = 0,
        /// RtCarInfo of the player's car at every physics step.
        SubscribeUpdate = 1,
        /// RtLap of every car at the end of its lap.
        SubscribeSpot = 2,
        /// Stop sending.
        Dismiss = 3,
    };

    struct HandshakerResponse
    {
        Text<50> carName{};
        Text<50> driverName{};
        /// 4242 for now, says the documentation.
        qint32 identifier = 0;
        /// 1 for now.
        qint32 version = 0;
        Text<50> trackName{};
        Text<50> trackConfig{};
    };

    /// The player's car. Wheel arrays: the documentation does not give their order; the shared memory's is front left,
    /// front right, rear left, rear right.
    struct RtCarInfo
    {
        /// 'a', says the documentation.
        char identifier = 0;
        /// The size of the struct.
        qint32 size = 0;
        float speedKmh = 0;
        float speedMph = 0;
        float speedMs = 0;
        // One byte each. Not bool: a byte other than 0 or 1 would be undefined behaviour in a C++ bool.
        // Egocentrix/AC-UDP-Connection reads the last two at 26 and 27 instead of 24 and 25; C's layout and
        // rickwest/ac-remote-telemetry-client say 24 and 25.
        quint8 isAbsEnabled = 0;
        quint8 isAbsInAction = 0;
        quint8 isTcInAction = 0;
        quint8 isTcEnabled = 0;
        quint8 isInPit = 0;
        quint8 isEngineLimiterOn = 0;
        float accGVertical = 0;
        float accGHorizontal = 0;
        float accGFrontal = 0;
        /// Milliseconds.
        qint32 lapTime = 0;
        qint32 lastLap = 0;
        qint32 bestLap = 0;
        qint32 lapCount = 0;
        float gas = 0;
        float brake = 0;
        float clutch = 0;
        float engineRpm = 0;
        float steer = 0;
        qint32 gear = 0;
        float cgHeight = 0;
        Wheels wheelAngularSpeed{};
        Wheels slipAngle{};
        Wheels slipAngleContactPatch{};
        Wheels slipRatio{};
        Wheels tyreSlip{};
        Wheels ndSlip{};
        Wheels load{};
        Wheels dy{};
        Wheels mz{};
        Wheels tyreDirtyLevel{};
        /// Radians.
        Wheels camberRad{};
        Wheels tyreRadius{};
        Wheels tyreLoadedRadius{};
        Wheels suspensionHeight{};
        /// 0 at the start line to 1 at the finish.
        float carPositionNormalized = 0;
        float carSlope = 0;
        Vec3 carCoordinates;
    };

    /// A car that finished a lap.
    struct RtLap
    {
        qint32 carIdentifierNumber = 0;
        qint32 lap = 0;
        Text<50> driverName{};
        Text<50> carName{};
        /// Milliseconds.
        qint32 time = 0;
    };

    static_assert(sizeof(HandshakerResponse) == 408);
    static_assert(sizeof(RtCarInfo) == 328);
    static_assert(sizeof(RtLap) == 212);

    using RemoteTelemetryReply = std::variant<HandshakerResponse, RtCarInfo, RtLap>;

    /// The 12 bytes the client sends to port 9996: identifier and version 1 (unused by the game), and the operation.
    [[nodiscard]] QByteArray handshaker(Operation operation);

    /// One datagram from the game, told apart by its size.
    std::expected<RemoteTelemetryReply, ParseError> parseRemoteTelemetry(QByteArrayView datagram);
} // namespace AcData
