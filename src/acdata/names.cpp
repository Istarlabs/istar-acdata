// SPDX-FileCopyrightText: 2026 Pascal Klose
// SPDX-License-Identifier: LGPL-3.0-or-later

#include "acdata/names.h"

#include <utility>

namespace AcData
{
    namespace
    {
        template <typename Enum>
        QString unnamed(Enum value)
        {
            return QString::number(std::to_underlying(value));
        }
    } // namespace

    QString gameName(Game game)
    {
        switch (game)
        {
            case Game::AssettoCorsa:
                return QStringLiteral("Assetto Corsa");
            case Game::AssettoCorsaCompetizione:
                return QStringLiteral("Assetto Corsa Competizione");
            case Game::AssettoCorsaEvo:
                return QStringLiteral("Assetto Corsa EVO");
        }

        return unnamed(game);
    }

    QString evoSessionTypeName(EvoSessionType session)
    {
        switch (session)
        {
            case EvoSessionType::Unknown:
                return QStringLiteral("Unknown");
            case EvoSessionType::TimeAttack:
                return QStringLiteral("Time attack");
            case EvoSessionType::Race:
                return QStringLiteral("Race");
            case EvoSessionType::HotStint:
                return QStringLiteral("Hot stint");
            case EvoSessionType::Cruise:
                return QStringLiteral("Cruise");
        }

        return unnamed(session);
    }

    QString evoFlagName(EvoFlagType flag)
    {
        switch (flag)
        {
            case EvoFlagType::None:
                return QStringLiteral("No flag");
            case EvoFlagType::White:
                return QStringLiteral("White");
            case EvoFlagType::Green:
                return QStringLiteral("Green");
            case EvoFlagType::Red:
                return QStringLiteral("Red");
            case EvoFlagType::Blue:
                return QStringLiteral("Blue");
            case EvoFlagType::Yellow:
                return QStringLiteral("Yellow");
            case EvoFlagType::Black:
                return QStringLiteral("Black");
            case EvoFlagType::BlackWhite:
                return QStringLiteral("Black and white");
            case EvoFlagType::Checkered:
                return QStringLiteral("Checkered");
            case EvoFlagType::OrangeCircle:
                return QStringLiteral("Black with orange circle");
            case EvoFlagType::RedYellowStripes:
                return QStringLiteral("Red and yellow stripes");
        }

        return unnamed(flag);
    }

    QString carLocationName(EvoCarLocation location)
    {
        switch (location)
        {
            case EvoCarLocation::Unassigned:
                return QStringLiteral("Unassigned");
            case EvoCarLocation::Pitlane:
                return QStringLiteral("Pit lane");
            case EvoCarLocation::PitEntry:
                return QStringLiteral("Pit entry");
            case EvoCarLocation::PitExit:
                return QStringLiteral("Pit exit");
            case EvoCarLocation::Track:
                return QStringLiteral("Track");
        }

        return unnamed(location);
    }

    QString engineTypeName(EvoEngineType engine)
    {
        switch (engine)
        {
            case EvoEngineType::InternalCombustion:
                return QStringLiteral("Internal combustion");
            case EvoEngineType::ElectricMotor:
                return QStringLiteral("Electric motor");
        }

        return unnamed(engine);
    }

    QString startingGripName(EvoStartingGrip grip)
    {
        switch (grip)
        {
            case EvoStartingGrip::Green:
                return QStringLiteral("Green");
            case EvoStartingGrip::Fast:
                return QStringLiteral("Fast");
            case EvoStartingGrip::Optimum:
                return QStringLiteral("Optimum");
        }

        return unnamed(grip);
    }

    QString statusName(Status status)
    {
        switch (status)
        {
            case Status::Off:
                return QStringLiteral("Off");
            case Status::Replay:
                return QStringLiteral("Replay");
            case Status::Live:
                return QStringLiteral("Live");
            case Status::Pause:
                return QStringLiteral("Pause");
        }

        return unnamed(status);
    }

    QString sessionTypeName(SessionType session)
    {
        switch (session)
        {
            case SessionType::Unknown:
                return QStringLiteral("Unknown");
            case SessionType::Practice:
                return QStringLiteral("Practice");
            case SessionType::Qualify:
                return QStringLiteral("Qualifying");
            case SessionType::Race:
                return QStringLiteral("Race");
            case SessionType::Hotlap:
                return QStringLiteral("Hotlap");
            case SessionType::TimeAttack:
                return QStringLiteral("Time attack");
            case SessionType::Drift:
                return QStringLiteral("Drift");
            case SessionType::Drag:
                return QStringLiteral("Drag");
            case SessionType::Hotstint:
                return QStringLiteral("Hotstint");
            case SessionType::HotstintSuperpole:
                return QStringLiteral("Hotstint superpole");
        }

        return unnamed(session);
    }

    QString flagName(FlagType flag)
    {
        switch (flag)
        {
            case FlagType::None:
                return QStringLiteral("No flag");
            case FlagType::Blue:
                return QStringLiteral("Blue");
            case FlagType::Yellow:
                return QStringLiteral("Yellow");
            case FlagType::Black:
                return QStringLiteral("Black");
            case FlagType::White:
                return QStringLiteral("White");
            case FlagType::Checkered:
                return QStringLiteral("Checkered");
            case FlagType::Penalty:
                return QStringLiteral("Penalty");
            case FlagType::Green:
                return QStringLiteral("Green");
            case FlagType::Orange:
                return QStringLiteral("Orange");
        }

        return unnamed(flag);
    }

    QString penaltyName(PenaltyType penalty)
    {
        switch (penalty)
        {
            case PenaltyType::None:
                return QStringLiteral("None");
            case PenaltyType::DriveThroughCutting:
                return QStringLiteral("Drive-through for cutting");
            case PenaltyType::StopAndGo10Cutting:
                return QStringLiteral("10 s stop-and-go for cutting");
            case PenaltyType::StopAndGo20Cutting:
                return QStringLiteral("20 s stop-and-go for cutting");
            case PenaltyType::StopAndGo30Cutting:
                return QStringLiteral("30 s stop-and-go for cutting");
            case PenaltyType::DisqualifiedCutting:
                return QStringLiteral("Disqualified for cutting");
            case PenaltyType::RemoveBestLaptimeCutting:
                return QStringLiteral("Best lap time removed for cutting");
            case PenaltyType::DriveThroughPitSpeeding:
                return QStringLiteral("Drive-through for pit speeding");
            case PenaltyType::StopAndGo10PitSpeeding:
                return QStringLiteral("10 s stop-and-go for pit speeding");
            case PenaltyType::StopAndGo20PitSpeeding:
                return QStringLiteral("20 s stop-and-go for pit speeding");
            case PenaltyType::StopAndGo30PitSpeeding:
                return QStringLiteral("30 s stop-and-go for pit speeding");
            case PenaltyType::DisqualifiedPitSpeeding:
                return QStringLiteral("Disqualified for pit speeding");
            case PenaltyType::RemoveBestLaptimePitSpeeding:
                return QStringLiteral("Best lap time removed for pit speeding");
            case PenaltyType::DisqualifiedIgnoredMandatoryPit:
                return QStringLiteral("Disqualified for ignoring the mandatory pit stop");
            case PenaltyType::PostRaceTime:
                return QStringLiteral("Post-race time penalty");
            case PenaltyType::DisqualifiedTrolling:
                return QStringLiteral("Disqualified for trolling");
            case PenaltyType::DisqualifiedPitEntry:
                return QStringLiteral("Disqualified at pit entry");
            case PenaltyType::DisqualifiedPitExit:
                return QStringLiteral("Disqualified at pit exit");
            case PenaltyType::DisqualifiedWrongway:
                return QStringLiteral("Disqualified for driving the wrong way");
            case PenaltyType::DriveThroughIgnoredDriverStint:
                return QStringLiteral("Drive-through for ignoring the driver stint");
            case PenaltyType::DisqualifiedIgnoredDriverStint:
                return QStringLiteral("Disqualified for ignoring the driver stint");
            case PenaltyType::DisqualifiedExceededDriverStintLimit:
                return QStringLiteral("Disqualified for exceeding the driver stint limit");
        }

        return unnamed(penalty);
    }

    QString trackGripName(TrackGripStatus grip)
    {
        switch (grip)
        {
            case TrackGripStatus::Green:
                return QStringLiteral("Green");
            case TrackGripStatus::Fast:
                return QStringLiteral("Fast");
            case TrackGripStatus::Optimum:
                return QStringLiteral("Optimum");
            case TrackGripStatus::Greasy:
                return QStringLiteral("Greasy");
            case TrackGripStatus::Damp:
                return QStringLiteral("Damp");
            case TrackGripStatus::Wet:
                return QStringLiteral("Wet");
            case TrackGripStatus::Flooded:
                return QStringLiteral("Flooded");
        }

        return unnamed(grip);
    }

    QString rainIntensityName(RainIntensity rain)
    {
        switch (rain)
        {
            case RainIntensity::NoRain:
                return QStringLiteral("No rain");
            case RainIntensity::Drizzle:
                return QStringLiteral("Drizzle");
            case RainIntensity::LightRain:
                return QStringLiteral("Light rain");
            case RainIntensity::MediumRain:
                return QStringLiteral("Medium rain");
            case RainIntensity::HeavyRain:
                return QStringLiteral("Heavy rain");
            case RainIntensity::Thunderstorm:
                return QStringLiteral("Thunderstorm");
        }

        return unnamed(rain);
    }
} // namespace AcData
