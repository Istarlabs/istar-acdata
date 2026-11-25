// SPDX-FileCopyrightText: 2026 Pascal Klose
// SPDX-License-Identifier: LGPL-3.0-or-later

#pragma once

#include <QStringView>

#include <optional>
#include <span>

namespace AcData
{
    /// A car of ACC, as the appendices of Kunos' shared memory documentation (v1.8.12, 2022) list it. Cars released
    /// after that document are not in the table.
    struct AccCar
    {
        /// What StaticInfo::carModel holds, for example "porsche_991ii_gt3_r".
        QStringView kunosId{};
        QStringView name{};
        /// The id the broadcasting API uses.
        int carModelId = 0;
        /// Degrees lock to lock: what a wheel should be set to for this car.
        int maxSteeringAngle = 0;
        int maxRpm = 0;
    };

    /// Every car in the table.
    [[nodiscard]] std::span<const AccCar> accCars();

    /// The car with this Kunos id, or nothing for a car the table does not have.
    [[nodiscard]] std::optional<AccCar> accCar(QStringView kunosId);
} // namespace AcData
