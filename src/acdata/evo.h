// SPDX-FileCopyrightText: 2026 Pascal Klose
// SPDX-License-Identifier: LGPL-3.0-or-later

#pragma once

#include "acdata/pages.h"
#include "acdata/parser.h"

#include <QByteArrayView>

#include <array>
#include <bit>
#include <expected>

/// Assetto Corsa EVO's shared memory (from version 0.6): acevo_pmf_physics, acevo_pmf_graphics, acevo_pmf_static.
///
/// The physics page is ACC's layout (Physics in pages.h, read with parsePhysics(page, Game::AssettoCorsaEvo)); the
/// graphics and static pages are EVO's own and live here. Kunos documents them in the forum thread "ACE Shared Memory
/// API Documentation" (2026), whose Google Doc could not be read for this library; the layout follows the C header of
/// dSyncro/acevo-shared-memory (MIT), cross-checked against live-telemetry-evo's field reference (its physics offsets
/// checked against the game) and py-acevo. The game is in early access: the layout may still change, and the static
/// page's smVersion says which one is written.
///
/// EVO packs to 4 bytes and writes 8-byte integers, so these structs need the pragma: without it a compiler would
/// align the quint64 fields to 8 and every offset after the first would move. Text is single-byte here, not UTF-16.
/// Flags are quint8, not bool: a byte other than 0 or 1 would be undefined behaviour in a C++ bool.
namespace AcData
{
    inline constexpr auto EvoPhysicsPageName = "acevo_pmf_physics";
    inline constexpr auto EvoGraphicsPageName = "acevo_pmf_graphics";
    inline constexpr auto EvoStaticPageName = "acevo_pmf_static";

    enum class EvoSessionType : qint32
    {
        Unknown = -1,
        TimeAttack = 0,
        Race = 1,
        HotStint = 2,
        Cruise = 3,
    };

    /// Not ACC's numbers.
    enum class EvoFlagType : qint32
    {
        None = 0,
        White = 1,
        Green = 2,
        Red = 3,
        Blue = 4,
        Yellow = 5,
        Black = 6,
        BlackWhite = 7,
        Checkered = 8,
        OrangeCircle = 9,
        RedYellowStripes = 10,
    };

    enum class EvoCarLocation : qint32
    {
        Unassigned = 0,
        Pitlane = 1,
        PitEntry = 2,
        PitExit = 3,
        Track = 4,
    };

    enum class EvoEngineType : qint32
    {
        InternalCombustion = 0,
        ElectricMotor = 1,
    };

    enum class EvoStartingGrip : qint32
    {
        Green = 0,
        Fast = 1,
        Optimum = 2,
    };

#pragma pack(push, 4)

    /// A car's 128-bit id, as two halves. A struct of its own, declared under the pragma, so it is 4-byte aligned like
    /// the page: a std::array<quint64, 2> would claim 8-byte alignment it does not have here. Read the halves by value
    /// (`const quint64 a = id.a;`): a reference to a packed quint64 is misaligned.
    struct EvoCarId
    {
        quint64 a = 0;
        quint64 b = 0;
    };

    /// One corner's tyre and brake. 256 bytes, the rest reserved.
    struct EvoTyreState
    {
        float slip = 0;
        quint8 lock = 0;
        /// psi.
        float tyrePressure = 0;
        /// °C.
        float tyreTemperatureC = 0;
        float brakeTemperatureC = 0;
        float brakePressure = 0;
        /// Inner, centre and outer edge, °C.
        float tyreTemperatureLeft = 0;
        float tyreTemperatureCenter = 0;
        float tyreTemperatureRight = 0;
        ByteText<33> tyreCompoundFront{};
        ByteText<33> tyreCompoundRear{};
        /// 0 to 1 within the target range.
        float tyreNormalizedPressure = 0;
        float tyreNormalizedTemperatureLeft = 0;
        float tyreNormalizedTemperatureCenter = 0;
        float tyreNormalizedTemperatureRight = 0;
        float brakeNormalizedTemperature = 0;
        float tyreNormalizedTemperatureCore = 0;
        std::array<char, 128> reserved{};
    };

    /// 0 undamaged to 1 destroyed. 128 bytes.
    struct EvoDamageState
    {
        float damageFront = 0;
        float damageRear = 0;
        float damageLeft = 0;
        float damageRight = 0;
        float damageCenter = 0;
        float damageSuspensionLf = 0;
        float damageSuspensionRf = 0;
        float damageSuspensionLr = 0;
        float damageSuspensionRr = 0;
        std::array<char, 92> reserved{};
    };

    /// Each pit stop service: -1 not done, 0 completed, 1 in progress. 64 bytes.
    struct EvoPitInfo
    {
        qint8 damage = 0;
        qint8 fuel = 0;
        qint8 tyresLf = 0;
        qint8 tyresRf = 0;
        qint8 tyresLr = 0;
        qint8 tyresRr = 0;
        std::array<char, 58> reserved{};
    };

    /// The driver's electronics and setup levels. 128 bytes.
    struct EvoElectronics
    {
        qint8 tcLevel = 0;
        qint8 tcCutLevel = 0;
        qint8 absLevel = 0;
        qint8 escLevel = 0;
        qint8 ebbLevel = 0;
        /// Front share, 0.56 = 56 % front.
        float brakeBias = 0;
        qint8 engineMapLevel = 0;
        float turboLevel = 0;
        qint8 ersDeploymentMap = 0;
        float ersRechargeMap = 0;
        quint8 isErsHeatChargingOn = 0;
        quint8 isErsOvertakeModeOn = 0;
        quint8 isDrsOpen = 0;
        qint8 diffPowerLevel = 0;
        qint8 diffCoastLevel = 0;
        qint8 frontBumpDamperLevel = 0;
        qint8 frontReboundDamperLevel = 0;
        qint8 rearBumpDamperLevel = 0;
        qint8 rearReboundDamperLevel = 0;
        quint8 isIgnitionOn = 0;
        quint8 isPitlimiterOn = 0;
        qint8 activePerformanceMode = 0;
        std::array<char, 88> reserved{};
    };

    /// Lights, wipers and displays. 128 bytes.
    struct EvoInstrumentation
    {
        qint8 mainLightStage = 0;
        qint8 specialLightStage = 0;
        qint8 cockpitLightStage = 0;
        qint8 wiperLevel = 0;
        quint8 rainLights = 0;
        quint8 directionLightLeft = 0;
        quint8 directionLightRight = 0;
        quint8 flashingLights = 0;
        quint8 warningLights = 0;
        qint8 selectedDisplayIndex = 0;
        std::array<qint8, 16> displayCurrentPageIndex{};
        quint8 areHeadlightsVisible = 0;
        std::array<char, 101> reserved{};
    };

    /// The session as the server runs it. 256 bytes.
    struct EvoSessionState
    {
        ByteText<33> phaseName{};
        ByteText<15> timeLeft{};
        qint32 timeLeftMs = 0;
        ByteText<15> waitTime{};
        qint32 totalLap = 0;
        qint32 currentLap = 0;
        qint32 lightsOn = 0;
        qint32 lightsMode = 0;
        float lapLengthKm = 0;
        qint32 endSessionFlag = 0;
        ByteText<15> timeToNextSession{};
        quint8 disconnectedFromServer = 0;
        quint8 restartSeasonEnabled = 0;
        quint8 uiEnableDrive = 0;
        quint8 uiEnableSetup = 0;
        quint8 isReadyToNextBlinking = 0;
        quint8 showWaitingForPlayers = 0;
        std::array<char, 140> reserved{};
    };

    /// The HUD's lap times as text. 256 bytes.
    struct EvoTimingState
    {
        ByteText<15> currentLaptime{};
        ByteText<15> deltaCurrent{};
        /// +1 slower, -1 faster, 0 hidden.
        qint32 deltaCurrentP = 0;
        ByteText<15> lastLaptime{};
        ByteText<15> deltaLast{};
        qint32 deltaLastP = 0;
        ByteText<15> bestLaptime{};
        ByteText<15> idealLaptime{};
        ByteText<15> totalTime{};
        quint8 isInvalid = 0;
        std::array<char, 137> reserved{};
    };

    /// The assists in use. 64 bytes.
    struct EvoAssistsState
    {
        quint8 autoGear = 0;
        quint8 autoBlip = 0;
        quint8 autoClutch = 0;
        quint8 autoClutchOnStart = 0;
        quint8 manualIgnitionEStart = 0;
        quint8 autoPitLimiter = 0;
        quint8 standingStartAssist = 0;
        float autoSteer = 0;
        float arcadeStabilityControl = 0;
        std::array<char, 48> reserved{};
    };

    /// SPageFileGraphicEvo: the HUD's view of the player's car and session, updated every rendered frame.
    struct EvoGraphics
    {
        qint32 packetId = 0;
        Status status = Status::Off;
        /// The car the camera shows.
        EvoCarId focusedCarId;
        EvoCarId playerCarId;
        quint16 rpm = 0;
        quint8 isRpmLimiterOn = 0;
        quint8 isChangeUpRpm = 0;
        quint8 isChangeDownRpm = 0;
        quint8 tcActive = 0;
        quint8 absActive = 0;
        quint8 escActive = 0;
        quint8 launchActive = 0;
        quint8 isIgnitionOn = 0;
        quint8 isEngineRunning = 0;
        quint8 kersIsCharging = 0;
        quint8 isWrongWay = 0;
        quint8 isDrsAvailable = 0;
        quint8 batteryIsCharging = 0;
        quint8 isMaxKjPerLapReached = 0;
        quint8 isMaxChargeKjPerLapReached = 0;
        qint16 displaySpeedKmh = 0;
        qint16 displaySpeedMph = 0;
        qint16 displaySpeedMs = 0;
        float pitspeedingDelta = 0;
        /// As Physics::gear: 0 reverse, 1 neutral.
        qint16 gearInt = 0;
        /// 0 to 1.
        float rpmPercent = 0;
        float gasPercent = 0;
        float brakePercent = 0;
        float handbrakePercent = 0;
        float clutchPercent = 0;
        /// -1 to 1.
        float steeringPercent = 0;
        float ffbStrength = 0;
        float carFfbMultiplier = 0;
        float waterTemperaturePercent = 0;
        float waterPressureBar = 0;
        float fuelPressureBar = 0;
        qint8 waterTemperatureC = 0;
        qint8 airTemperatureC = 0;
        float oilTemperatureC = 0;
        float oilPressureBar = 0;
        float exhaustTemperatureC = 0;
        float gForcesX = 0;
        float gForcesY = 0;
        float gForcesZ = 0;
        float turboBoost = 0;
        float turboBoostLevel = 0;
        float turboBoostPerc = 0;
        /// The steering wheel's rotation from centre, degrees.
        qint32 steerDegrees = 0;
        float currentKm = 0;
        quint32 totalKm = 0;
        quint32 totalDrivingTimeS = 0;
        qint32 timeOfDayHours = 0;
        qint32 timeOfDayMinutes = 0;
        qint32 timeOfDaySeconds = 0;
        qint32 deltaTimeMs = 0;
        qint32 currentLapTimeMs = 0;
        qint32 predictedLapTimeMs = 0;
        float fuelLiterCurrentQuantity = 0;
        float fuelLiterCurrentQuantityPercent = 0;
        float fuelLiterPerKm = 0;
        float kmPerFuelLiter = 0;
        /// Nm.
        float currentTorque = 0;
        qint32 currentBhp = 0;
        EvoTyreState tyreLf;
        EvoTyreState tyreRf;
        EvoTyreState tyreLr;
        EvoTyreState tyreRr;
        /// 0 at the start line to 1 at the finish.
        float npos = 0;
        float kersChargePerc = 0;
        float kersCurrentPerc = 0;
        float controlLockTime = 0;
        EvoDamageState carDamage;
        EvoCarLocation carLocation = EvoCarLocation::Unassigned;
        EvoPitInfo pitInfo;
        float fuelLiterUsed = 0;
        float fuelLiterPerLap = 0;
        float lapsPossibleWithFuel = 0;
        float batteryTemperature = 0;
        float batteryVoltage = 0;
        float instantaneousFuelLiterPerKm = 0;
        float instantaneousKmPerFuelLiter = 0;
        float gearRpmWindow = 0;
        EvoInstrumentation instrumentation;
        EvoInstrumentation instrumentationMinLimit;
        EvoInstrumentation instrumentationMaxLimit;
        EvoElectronics electronics;
        EvoElectronics electronicsMinLimit;
        EvoElectronics electronicsMaxLimit;
        EvoElectronics electronicsIsModifiable;
        qint32 totalLapCount = 0;
        quint32 currentPos = 0;
        quint32 totalDrivers = 0;
        qint32 lastLaptimeMs = 0;
        qint32 bestLaptimeMs = 0;
        EvoFlagType flag = EvoFlagType::None;
        EvoFlagType globalFlag = EvoFlagType::None;
        quint32 maxGears = 0;
        EvoEngineType engineType = EvoEngineType::InternalCombustion;
        quint8 hasKers = 0;
        quint8 isLastLap = 0;
        ByteText<33> performanceModeName{};
        float diffCoastRawValue = 0;
        float diffPowerRawValue = 0;
        qint32 raceCutGainedTimeMs = 0;
        qint32 distanceToDeadline = 0;
        float raceCutCurrentDelta = 0;
        EvoSessionState sessionState;
        EvoTimingState timingState;
        qint32 playerPing = 0;
        qint32 playerLatency = 0;
        qint32 playerCpuUsage = 0;
        qint32 playerCpuUsageAvg = 0;
        qint32 playerQos = 0;
        qint32 playerQosAvg = 0;
        qint32 playerFps = 0;
        qint32 playerFpsAvg = 0;
        ByteText<33> driverName{};
        ByteText<33> driverSurname{};
        ByteText<33> carModel{};
        quint8 isInPitBox = 0;
        quint8 isInPitLane = 0;
        quint8 isValidLap = 0;
        std::array<Vec3, 60> carCoordinates{};
        /// Seconds.
        float gapAhead = 0;
        float gapBehind = 0;
        quint8 activeCars = 0;
        float fuelPerLap = 0;
        float fuelEstimatedLaps = 0;
        EvoAssistsState assistsState;
        /// Litres.
        float maxFuel = 0;
        float maxTurboBoost = 0;
        quint8 useSingleCompound = 0;
        /// The ids of the cars in carCoordinates.
        std::array<EvoCarId, 60> carIds{};
    };

    /// SPageFileStaticEvo: written when a session loads.
    struct EvoStaticInfo
    {
        ByteText<15> smVersion{};
        ByteText<15> acEvoVersion{};
        EvoSessionType session = EvoSessionType::Unknown;
        ByteText<33> sessionName{};
        quint8 eventId = 0;
        quint8 sessionId = 0;
        EvoStartingGrip startingGrip = EvoStartingGrip::Green;
        float startingAmbientTemperatureC = 0;
        float startingGroundTemperatureC = 0;
        quint8 isStaticWeather = 0;
        quint8 isTimedRace = 0;
        quint8 isOnline = 0;
        qint32 numberOfSessions = 0;
        ByteText<33> nation{};
        float longitude = 0;
        float latitude = 0;
        ByteText<33> track{};
        ByteText<33> trackConfiguration{};
        float trackLengthM = 0;
    };

#pragma pack(pop)

    // The sub-structs' sizes are fixed by their reserved bytes; the pages' sizes follow from the fields.
    static_assert(alignof(EvoCarId) == 4);
    static_assert(sizeof(EvoTyreState) == 256);
    static_assert(sizeof(EvoDamageState) == 128);
    static_assert(sizeof(EvoPitInfo) == 64);
    static_assert(sizeof(EvoElectronics) == 128);
    static_assert(sizeof(EvoInstrumentation) == 128);
    static_assert(sizeof(EvoSessionState) == 256);
    static_assert(sizeof(EvoTimingState) == 256);
    static_assert(sizeof(EvoAssistsState) == 64);
    static_assert(sizeof(EvoGraphics) == 4900);
    static_assert(sizeof(EvoStaticInfo) == 208);

    /// The graphics page of Assetto Corsa EVO.
    std::expected<EvoGraphics, ParseError> parseEvoGraphics(QByteArrayView page);

    /// The static page of Assetto Corsa EVO.
    std::expected<EvoStaticInfo, ParseError> parseEvoStaticInfo(QByteArrayView page);

    /// EVO writes an int where ACC's Physics has the float currentMaxRpm.
    [[nodiscard]] inline qint32 evoCurrentMaxRpm(const Physics& physics)
    {
        return std::bit_cast<qint32>(physics.currentMaxRpm);
    }
} // namespace AcData
