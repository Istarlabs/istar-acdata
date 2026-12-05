// SPDX-FileCopyrightText: 2026 Pascal Klose
// SPDX-License-Identifier: LGPL-3.0-or-later

#pragma once

#include <QString>
#include <QtTypes>

#include <array>
#include <bit>
#include <cstddef>
#include <limits>

/// The three shared memory pages Assetto Corsa and Assetto Corsa Competizione write while they run.
///
/// The structs are the layout itself: the games' C structs, field by field, copied from the page as they are. Sizes
/// and the offsets the tests check come from Kunos' "ACC Shared Memory Documentation" v1.8.12, cross-checked against
/// the community layouts named in the README. Field names follow that document in lowerCamelCase. Wheel arrays are in
/// the games' order: front left, front right, rear left, rear right.
namespace AcData
{
    static_assert(std::endian::native == std::endian::little, "the pages are little-endian, as the games write them");

    /// The Windows file mapping names; under Proton a bridge makes them /dev/shm/<name>.
    inline constexpr auto PhysicsPageName = "acpmf_physics";
    inline constexpr auto GraphicsPageName = "acpmf_graphics";
    inline constexpr auto StaticPageName = "acpmf_static";

    /// A lap or split time that does not exist (yet): what ACC writes in the millisecond fields, and sends in the
    /// broadcasting API, before there is one. Its text fields show it as "35791:23:647".
    inline constexpr qint32 NoTime = std::numeric_limits<qint32>::max();

    enum class Game
    {
        /// Assetto Corsa (2014).
        AssettoCorsa,
        /// Assetto Corsa Competizione.
        AssettoCorsaCompetizione,
        /// Assetto Corsa EVO: its own page names and graphics and static pages (evo.h), ACC's physics layout.
        AssettoCorsaEvo,
    };

    enum class Status : qint32
    {
        Off = 0,
        Replay = 1,
        Live = 2,
        Pause = 3,
    };

    enum class SessionType : qint32
    {
        Unknown = -1,
        Practice = 0,
        Qualify = 1,
        Race = 2,
        Hotlap = 3,
        TimeAttack = 4,
        Drift = 5,
        Drag = 6,
        /// ACC only.
        Hotstint = 7,
        /// ACC only.
        HotstintSuperpole = 8,
    };

    enum class FlagType : qint32
    {
        None = 0,
        Blue = 1,
        Yellow = 2,
        Black = 3,
        White = 4,
        Checkered = 5,
        Penalty = 6,
        /// ACC only.
        Green = 7,
        /// ACC only.
        Orange = 8,
    };

    /// ACC only.
    enum class PenaltyType : qint32
    {
        None = 0,
        DriveThroughCutting = 1,
        StopAndGo10Cutting = 2,
        StopAndGo20Cutting = 3,
        StopAndGo30Cutting = 4,
        DisqualifiedCutting = 5,
        RemoveBestLaptimeCutting = 6,
        DriveThroughPitSpeeding = 7,
        StopAndGo10PitSpeeding = 8,
        StopAndGo20PitSpeeding = 9,
        StopAndGo30PitSpeeding = 10,
        DisqualifiedPitSpeeding = 11,
        RemoveBestLaptimePitSpeeding = 12,
        DisqualifiedIgnoredMandatoryPit = 13,
        PostRaceTime = 14,
        DisqualifiedTrolling = 15,
        DisqualifiedPitEntry = 16,
        DisqualifiedPitExit = 17,
        DisqualifiedWrongway = 18,
        DriveThroughIgnoredDriverStint = 19,
        DisqualifiedIgnoredDriverStint = 20,
        DisqualifiedExceededDriverStintLimit = 21,
    };

    /// ACC only.
    enum class TrackGripStatus : qint32
    {
        Green = 0,
        Fast = 1,
        Optimum = 2,
        Greasy = 3,
        Damp = 4,
        Wet = 5,
        Flooded = 6,
    };

    /// ACC only.
    enum class RainIntensity : qint32
    {
        NoRain = 0,
        Drizzle = 1,
        LightRain = 2,
        MediumRain = 3,
        HeavyRain = 4,
        Thunderstorm = 5,
    };

    struct Vec3
    {
        float x = 0;
        float y = 0;
        float z = 0;
    };

    /// Front left, front right, rear left, rear right.
    using Wheels = std::array<float, 4>;

    /// A text field: UTF-16 (the Windows wchar_t), ending at the first zero.
    template <std::size_t Length>
    using Text = std::array<char16_t, Length>;

    template <std::size_t Length>
    [[nodiscard]] QString text(const Text<Length>& field)
    {
        qsizetype length = 0;

        while (length < static_cast<qsizetype>(Length) && field[static_cast<std::size_t>(length)] != u'\0')
        {
            ++length;
        }

        return QString::fromUtf16(field.data(), length);
    }

    /// A text field of single bytes (EVO's char), ending at the first zero. Read as UTF-8, which ASCII is.
    template <std::size_t Length>
    using ByteText = std::array<char, Length>;

    template <std::size_t Length>
    [[nodiscard]] QString text(const ByteText<Length>& field)
    {
        qsizetype length = 0;

        while (length < static_cast<qsizetype>(Length) && field[static_cast<std::size_t>(length)] != '\0')
        {
            ++length;
        }

        return QString::fromUtf8(field.data(), length);
    }

    /// SPageFilePhysics: the player's car, updated at every graphics step.
    ///
    /// Assetto Corsa fills the fields up to localVelocity (its version 1.12 layout); what follows is ACC's. Fields
    /// marked "AC only" are written by Assetto Corsa and stay zero in ACC. Assetto Corsa EVO writes the same 800 bytes
    /// with three fields used differently, marked "EVO".
    struct Physics
    {
        qint32 packetId = 0;
        /// 0 to 1.
        float gas = 0;
        /// 0 to 1.
        float brake = 0;
        /// Kilograms, says the PDF. EVO: litres.
        float fuel = 0;
        /// 0 reverse, 1 neutral, 2 first gear: the PDF does not say; the community readers have it so, and ACC 1.9
        /// writes 0 while the car moves backwards.
        qint32 gear = 0;
        qint32 rpm = 0;
        /// -1 to 1.
        float steerAngle = 0;
        float speedKmh = 0;
        /// World coordinates.
        Vec3 velocity;
        /// G, world coordinates.
        Vec3 accG;
        Wheels wheelSlip{};
        /// Not filled by ACC.
        Wheels wheelLoad{};
        Wheels wheelPressure{};
        /// rad/s.
        Wheels wheelAngularSpeed{};
        Wheels tyreWear{};
        Wheels tyreDirtyLevel{};
        Wheels tyreCoreTemp{};
        /// Radians. Not filled by ACC.
        Wheels camberRad{};
        Wheels suspensionTravel{};
        float drs = 0;
        /// Traction control in action.
        float tc = 0;
        float heading = 0;
        float pitch = 0;
        float roll = 0;
        /// Not filled by ACC.
        float cgHeight = 0;
        /// Front, rear, left, right, centre.
        std::array<float, 5> carDamage{};
        qint32 numberOfTyresOut = 0;
        qint32 pitLimiterOn = 0;
        /// ABS in action.
        float abs = 0;
        /// AC only.
        float kersCharge = 0;
        /// AC only.
        float kersInput = 0;
        qint32 autoshifterOn = 0;
        /// Front, rear. Not filled by ACC.
        std::array<float, 2> rideHeight{};
        float turboBoost = 0;
        float ballast = 0;
        /// Not filled by ACC.
        float airDensity = 0;
        float airTemp = 0;
        float roadTemp = 0;
        /// Local coordinates.
        Vec3 localAngularVel;
        /// The force feedback signal the game sends to the wheel.
        float finalFF = 0;
        /// AC only.
        float performanceMeter = 0;
        /// AC only.
        qint32 engineBrake = 0;
        /// AC only.
        qint32 ersRecoveryLevel = 0;
        /// AC only.
        qint32 ersPowerLevel = 0;
        /// AC only.
        qint32 ersHeatCharging = 0;
        /// AC only.
        qint32 ersIsCharging = 0;
        /// AC only.
        float kersCurrentKJ = 0;
        /// AC only.
        qint32 drsAvailable = 0;
        /// AC only.
        qint32 drsEnabled = 0;
        Wheels brakeTemp{};
        /// 0 to 1.
        float clutch = 0;
        /// AC only.
        Wheels tyreTempI{};
        /// AC only.
        Wheels tyreTempM{};
        /// AC only.
        Wheels tyreTempO{};
        qint32 isAIControlled = 0;
        std::array<Vec3, 4> tyreContactPoint{};
        std::array<Vec3, 4> tyreContactNormal{};
        std::array<Vec3, 4> tyreContactHeading{};
        /// Front share; ACC's dash shows it with a per-car offset.
        float brakeBias = 0;
        /// Local coordinates. The last field Assetto Corsa 1.12 writes.
        Vec3 localVelocity;

        // ACC from here on.

        /// AC only.
        qint32 p2pActivation = 0;
        /// AC only.
        qint32 p2pStatus = 0;
        /// An int, as acc_shared_memory_rs reads it; the PDF and simapi say float. ACC 1.9 writes the static page's
        /// maxRpm here (8650 for the Huracan GT3 Evo), which as a float would be a denormal. EVO writes an int as well.
        qint32 currentMaxRpm = 0;
        /// Not filled by ACC.
        Wheels mz{};
        /// Not filled by ACC.
        Wheels fx{};
        /// Not filled by ACC.
        Wheels fy{};
        Wheels slipRatio{};
        Wheels slipAngle{};
        qint32 tcInAction = 0;
        qint32 absInAction = 0;
        Wheels suspensionDamage{};
        Wheels tyreTemp{};
        float waterTemp = 0;
        /// EVO: the braking torque per wheel, Nm.
        Wheels brakePressure{};
        qint32 frontBrakeCompound = 0;
        qint32 rearBrakeCompound = 0;
        Wheels padLife{};
        Wheels discLife{};
        qint32 ignitionOn = 0;
        qint32 starterEngineOn = 0;
        qint32 isEngineRunning = 0;
        /// The vibrations ACC sends to the force feedback, meant for motion rigs and shakers.
        float kerbVibration = 0;
        float slipVibrations = 0;
        /// EVO: the road texture's vibrations.
        float gVibrations = 0;
        float absVibrations = 0;
    };

    /// SPageFileGraphic of ACC: timing, session and the car's electronics, updated at every graphics step.
    struct AccGraphics
    {
        qint32 packetId = 0;
        Status status = Status::Off;
        SessionType session = SessionType::Unknown;
        Text<15> currentTime{};
        Text<15> lastTime{};
        Text<15> bestTime{};
        Text<15> split{};
        qint32 completedLaps = 0;
        qint32 position = 0;
        /// Milliseconds.
        qint32 iCurrentTime = 0;
        /// Milliseconds, NoTime before the first lap.
        qint32 iLastTime = 0;
        /// Milliseconds, NoTime until a valid lap.
        qint32 iBestTime = 0;
        float sessionTimeLeft = 0;
        float distanceTraveled = 0;
        qint32 isInPit = 0;
        qint32 currentSectorIndex = 0;
        /// Milliseconds.
        qint32 lastSectorTime = 0;
        qint32 numberOfLaps = 0;
        Text<33> tyreCompound{};
        float replayTimeMultiplier = 0;
        /// 0 at the start line to 1 at the finish.
        float normalizedCarPosition = 0;
        qint32 activeCars = 0;
        std::array<Vec3, 60> carCoordinates{};
        std::array<qint32, 60> carId{};
        qint32 playerCarId = 0;
        float penaltyTime = 0;
        FlagType flag = FlagType::None;
        PenaltyType penalty = PenaltyType::None;
        qint32 idealLineOn = 0;
        qint32 isInPitLane = 0;
        float surfaceGrip = 0;
        qint32 mandatoryPitDone = 0;
        /// m/s.
        float windSpeed = 0;
        /// Radians.
        float windDirection = 0;
        qint32 isSetupMenuVisible = 0;
        qint32 mainDisplayIndex = 0;
        qint32 secondaryDisplayIndex = 0;
        /// Traction control level.
        qint32 tc = 0;
        qint32 tcCut = 0;
        qint32 engineMap = 0;
        /// ABS level.
        qint32 abs = 0;
        /// Litres.
        float fuelXLap = 0;
        qint32 rainLights = 0;
        qint32 flashingLights = 0;
        qint32 lightsStage = 0;
        float exhaustTemperature = 0;
        qint32 wiperLv = 0;
        /// Milliseconds.
        qint32 driverStintTotalTimeLeft = 0;
        /// Milliseconds.
        qint32 driverStintTimeLeft = 0;
        qint32 rainTyres = 0;
        qint32 sessionIndex = 0;
        float usedFuel = 0;
        Text<15> deltaLapTime{};
        qint32 iDeltaLapTime = 0;
        Text<15> estimatedLapTime{};
        /// Milliseconds, NoTime without a best lap to estimate from.
        qint32 iEstimatedLapTime = 0;
        qint32 isDeltaPositive = 0;
        qint32 iSplit = 0;
        qint32 isValidLap = 0;
        float fuelEstimatedLaps = 0;
        Text<33> trackStatus{};
        qint32 missingMandatoryPits = 0;
        /// Time of day, seconds.
        float clock = 0;
        qint32 directionLightsLeft = 0;
        qint32 directionLightsRight = 0;
        qint32 globalYellow = 0;
        qint32 globalYellow1 = 0;
        qint32 globalYellow2 = 0;
        qint32 globalYellow3 = 0;
        qint32 globalWhite = 0;
        qint32 globalGreen = 0;
        qint32 globalChequered = 0;
        qint32 globalRed = 0;
        qint32 mfdTyreSet = 0;
        float mfdFuelToAdd = 0;
        float mfdTyrePressureLf = 0;
        float mfdTyrePressureRf = 0;
        float mfdTyrePressureLr = 0;
        float mfdTyrePressureRr = 0;
        TrackGripStatus trackGripStatus = TrackGripStatus::Green;
        RainIntensity rainIntensity = RainIntensity::NoRain;
        RainIntensity rainIntensityIn10min = RainIntensity::NoRain;
        RainIntensity rainIntensityIn30min = RainIntensity::NoRain;
        qint32 currentTyreSet = 0;
        qint32 strategyTyreSet = 0;
        /// Milliseconds.
        qint32 gapAhead = 0;
        qint32 gapBehind = 0;
    };

    /// SPageFileGraphic of Assetto Corsa (version 1.13 layout). Its start is ACC's; from carCoordinates on it differs.
    struct AcGraphics
    {
        qint32 packetId = 0;
        Status status = Status::Off;
        SessionType session = SessionType::Unknown;
        Text<15> currentTime{};
        Text<15> lastTime{};
        Text<15> bestTime{};
        Text<15> split{};
        qint32 completedLaps = 0;
        qint32 position = 0;
        qint32 iCurrentTime = 0;
        qint32 iLastTime = 0;
        qint32 iBestTime = 0;
        float sessionTimeLeft = 0;
        float distanceTraveled = 0;
        qint32 isInPit = 0;
        qint32 currentSectorIndex = 0;
        qint32 lastSectorTime = 0;
        qint32 numberOfLaps = 0;
        Text<33> tyreCompound{};
        float replayTimeMultiplier = 0;
        float normalizedCarPosition = 0;
        /// The player's car only.
        Vec3 carCoordinates;
        float penaltyTime = 0;
        FlagType flag = FlagType::None;
        qint32 idealLineOn = 0;
        qint32 isInPitLane = 0;
        float surfaceGrip = 0;
        qint32 mandatoryPitDone = 0;
    };

    /// SPageFileStatic: what does not change while a session runs.
    ///
    /// Assetto Corsa fills the fields up to pitWindowEnd (its version 1.13 layout); the last three are ACC's.
    struct StaticInfo
    {
        Text<15> smVersion{};
        Text<15> acVersion{};
        qint32 numberOfSessions = 0;
        qint32 numCars = 0;
        /// ACC: the Kunos id, as in cars.h.
        Text<33> carModel{};
        Text<33> track{};
        Text<33> playerName{};
        Text<33> playerSurname{};
        Text<33> playerNick{};
        qint32 sectorCount = 0;
        /// Not filled by ACC.
        float maxTorque = 0;
        /// Not filled by ACC.
        float maxPower = 0;
        qint32 maxRpm = 0;
        float maxFuel = 0;
        /// Not filled by ACC.
        Wheels suspensionMaxTravel{};
        /// Not filled by ACC.
        Wheels tyreRadius{};
        float maxTurboBoost = 0;
        float deprecated1 = 0;
        float deprecated2 = 0;
        qint32 penaltiesEnabled = 0;
        float aidFuelRate = 0;
        float aidTireRate = 0;
        float aidMechanicalDamage = 0;
        /// A float in the PDF; mdjarv and simapi read an int. Unchecked against the game.
        float allowTyreBlankets = 0;
        float aidStability = 0;
        qint32 aidAutoClutch = 0;
        qint32 aidAutoBlip = 0;
        /// AC only.
        qint32 hasDrs = 0;
        /// AC only.
        qint32 hasErs = 0;
        /// AC only.
        qint32 hasKers = 0;
        /// AC only.
        float kersMaxJ = 0;
        /// AC only.
        qint32 engineBrakeSettingsCount = 0;
        /// AC only.
        qint32 ersPowerControllerCount = 0;
        /// AC only.
        float trackSplineLength = 0;
        /// AC only. 15 characters: the PDF gives no length, mdjarv and simapi say 15, and only 15 adds up to ACC's 784
        /// bytes (acc_shared_memory_rs reads 33 and is off from here on).
        Text<15> trackConfiguration{};
        /// AC only.
        float ersMaxJ = 0;
        /// AC only.
        qint32 isTimedRace = 0;
        /// AC only.
        qint32 hasExtraLap = 0;
        /// AC only.
        Text<33> carSkin{};
        /// AC only.
        qint32 reversedGridPositions = 0;
        /// Seconds into the race.
        qint32 pitWindowStart = 0;
        qint32 pitWindowEnd = 0;

        // ACC from here on.

        qint32 isOnline = 0;
        Text<33> dryTyresName{};
        Text<33> wetTyresName{};
    };

    // The sizes the games write. A compiler that lays the structs out differently fails here, not in a game.
    static_assert(sizeof(Physics) == 800);
    static_assert(sizeof(AccGraphics) == 1588);
    static_assert(sizeof(AcGraphics) == 288);
    static_assert(sizeof(StaticInfo) == 784);

    /// How much of a page Assetto Corsa writes: Physics up to localVelocity, StaticInfo up to pitWindowEnd.
    inline constexpr std::size_t AcPhysicsSize = offsetof(Physics, p2pActivation);
    inline constexpr std::size_t AcStaticInfoSize = offsetof(StaticInfo, isOnline);
    static_assert(AcPhysicsSize == 580);
    static_assert(AcStaticInfoSize == 648);
} // namespace AcData
