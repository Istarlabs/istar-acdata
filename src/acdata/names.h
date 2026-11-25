// SPDX-FileCopyrightText: 2026 Pascal Klose
// SPDX-License-Identifier: LGPL-3.0-or-later

#pragma once

#include "acdata/pages.h"

#include <QString>

/// English names for the games' numbers. A number without a name comes back as the number, so nothing is lost.
namespace AcData
{
    [[nodiscard]] QString gameName(Game game);
    [[nodiscard]] QString statusName(Status status);
    [[nodiscard]] QString sessionTypeName(SessionType session);
    [[nodiscard]] QString flagName(FlagType flag);
    [[nodiscard]] QString penaltyName(PenaltyType penalty);
    [[nodiscard]] QString trackGripName(TrackGripStatus grip);
    [[nodiscard]] QString rainIntensityName(RainIntensity rain);
} // namespace AcData
