// SPDX-FileCopyrightText: 2026 Pascal Klose
// SPDX-License-Identifier: LGPL-3.0-or-later

#pragma once

#include "acdata/parser.h"

#include <QByteArray>
#include <QByteArrayView>
#include <QList>
#include <QString>
#include <QStringView>

#include <expected>
#include <limits>
#include <variant>

/// ACC's UDP broadcasting API: the application registers with ACC (port and passwords in the player's
/// Documents/Assetto Corsa Competizione/Config/broadcasting.json), then ACC sends a realtime update of the session
/// and one per car at the interval asked for, the entry list and the track on request, and events such as a
/// completed lap. Positions, laps and lap times of every car - no pedals, no physics; those are in the shared memory.
///
/// Messages are little-endian and of variable length: a type byte, then fields, with texts as a 16-bit length and
/// UTF-8 bytes. The layout is protocol version 4, from Kunos' ksBroadcastingNetwork SDK (shipped with the game, in
/// sdk/broadcasting), cross-checked against prule/acc-messages' Kaitai description (MIT) and
/// toonknapen/accbroadcastingsdk. Only what an application needs to listen is covered: registering, the two
/// requests and unregistering; not the camera, HUD and replay commands.
namespace AcData::Broadcasting
{
    /// The port broadcasting.json usually names; the player can change it there.
    inline constexpr quint16 DefaultPort = 9000;
    inline constexpr quint8 ProtocolVersion = 4;
    /// A lap or split time that does not exist (yet).
    inline constexpr qint32 NoTime = std::numeric_limits<qint32>::max();

    /// Not the shared memory's numbers.
    enum class SessionType : quint8
    {
        Practice = 0,
        Qualifying = 4,
        Superpole = 9,
        Race = 10,
        Hotlap = 11,
        Hotstint = 12,
        HotlapSuperpole = 13,
        Replay = 14,
    };

    enum class SessionPhase : quint8
    {
        None = 0,
        Starting = 1,
        PreFormation = 2,
        FormationLap = 3,
        PreSession = 4,
        Session = 5,
        SessionOver = 6,
        PostSession = 7,
        ResultUi = 8,
    };

    enum class CarLocation : quint8
    {
        None = 0,
        Track = 1,
        Pitlane = 2,
        PitEntry = 3,
        PitExit = 4,
    };

    enum class CupCategory : quint8
    {
        OverallPro = 0,
        ProAm = 1,
        Am = 2,
        Silver = 3,
        National = 4,
    };

    enum class DriverCategory : quint8
    {
        Bronze = 0,
        Silver = 1,
        Gold = 2,
        Platinum = 3,
    };

    enum class EventType : quint8
    {
        None = 0,
        GreenFlag = 1,
        SessionOver = 2,
        PenaltyMessage = 3,
        Accident = 4,
        LapCompleted = 5,
        BestSessionLap = 6,
        BestPersonalLap = 7,
    };

    struct Lap
    {
        /// Milliseconds, NoTime if there is none.
        qint32 lapTimeMs = NoTime;
        quint16 carIndex = 0;
        quint16 driverIndex = 0;
        /// Milliseconds each, NoTime for a sector not driven.
        QList<qint32> splits;
        bool isInvalid = false;
        bool isValidForBest = false;
        bool isOutlap = false;
        bool isInlap = false;
    };

    /// ACC's answer to registerApplication().
    struct RegistrationResult
    {
        /// What every later request carries.
        qint32 connectionId = 0;
        bool success = false;
        /// No command password, or a wrong one: ACC sends but takes no commands.
        bool readOnly = false;
        QString errorMessage;
    };

    /// The session, at the interval asked for.
    struct RealtimeUpdate
    {
        quint16 eventIndex = 0;
        quint16 sessionIndex = 0;
        SessionType sessionType = SessionType::Practice;
        SessionPhase phase = SessionPhase::None;
        /// Milliseconds since the session started.
        float sessionTime = 0;
        /// Milliseconds the session has left.
        float sessionEndTime = 0;
        qint32 focusedCarIndex = 0;
        QString activeCameraSet;
        QString activeCamera;
        QString currentHudPage;
        bool isReplayPlaying = false;
        /// Only while a replay plays.
        float replaySessionTime = 0;
        float replayRemainingTime = 0;
        /// Seconds since midnight.
        float timeOfDay = 0;
        /// °C.
        qint8 ambientTemp = 0;
        qint8 trackTemp = 0;
        /// Tenths: 0 to 10.
        quint8 clouds = 0;
        quint8 rainLevel = 0;
        quint8 wetness = 0;
        Lap bestSessionLap;
    };

    /// One car, at the interval asked for.
    struct RealtimeCarUpdate
    {
        quint16 carIndex = 0;
        /// Changes with a driver swap.
        quint16 driverIndex = 0;
        quint8 driverCount = 0;
        /// -1 reverse, 0 neutral: Kunos' SDK subtracts 2 from the byte sent. Unchecked against the game.
        int gear = 0;
        float worldPosX = 0;
        float worldPosY = 0;
        float yaw = 0;
        CarLocation carLocation = CarLocation::None;
        quint16 kmh = 0;
        /// The official position, from 1.
        quint16 position = 0;
        quint16 cupPosition = 0;
        /// The position on track, from 1.
        quint16 trackPosition = 0;
        /// 0 to 1 around the track.
        float splinePosition = 0;
        quint16 laps = 0;
        /// Milliseconds to the best session lap.
        qint32 delta = 0;
        Lap bestSessionLap;
        Lap lastLap;
        Lap currentLap;
    };

    /// The cars in the session; each is described by an EntryListCar that follows.
    struct EntryList
    {
        qint32 connectionId = 0;
        QList<quint16> carIndexes;
    };

    struct Driver
    {
        QString firstName;
        QString lastName;
        QString shortName;
        DriverCategory category = DriverCategory::Bronze;
        quint16 nationality = 0;
    };

    struct EntryListCar
    {
        quint16 carIndex = 0;
        /// AccCar::carModelId in cars.h.
        quint8 carModelType = 0;
        QString teamName;
        qint32 raceNumber = 0;
        CupCategory cupCategory = CupCategory::OverallPro;
        /// Into drivers.
        qint8 currentDriverIndex = 0;
        quint16 nationality = 0;
        QList<Driver> drivers;
    };

    /// The track. ACC also sends its camera sets and HUD pages after these fields; they are not read.
    struct TrackData
    {
        qint32 connectionId = 0;
        QString trackName;
        qint32 trackId = 0;
        qint32 trackMeters = 0;
    };

    struct BroadcastingEvent
    {
        EventType type = EventType::None;
        /// Often a lap time.
        QString message;
        qint32 timeMs = 0;
        qint32 carIndex = 0;
    };

    using Message = std::variant<RegistrationResult, RealtimeUpdate, RealtimeCarUpdate, EntryList, EntryListCar,
                                 TrackData, BroadcastingEvent>;

    /// One datagram from ACC.
    std::expected<Message, ParseError> parseMessage(QByteArrayView datagram);

    /// Register with ACC: the passwords from broadcasting.json, and how often ACC sends the realtime updates.
    [[nodiscard]] QByteArray registerApplication(QStringView displayName, QStringView connectionPassword,
                                                 qint32 updateIntervalMs, QStringView commandPassword);
    [[nodiscard]] QByteArray unregisterApplication(qint32 connectionId);
    [[nodiscard]] QByteArray requestEntryList(qint32 connectionId);
    [[nodiscard]] QByteArray requestTrackData(qint32 connectionId);
} // namespace AcData::Broadcasting
