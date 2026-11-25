// SPDX-FileCopyrightText: 2026 Pascal Klose
// SPDX-License-Identifier: LGPL-3.0-or-later

#pragma once

#include "acdata/pages.h"

#include <QByteArrayView>
#include <QString>

#include <expected>

namespace AcData
{
    /// Why the bytes are not a page: there are fewer than the game writes. More is fine - a bridge maps a page as a
    /// larger file (simshmbridge: 2048 bytes) and leaves the rest zero.
    struct ParseError
    {
        /// What the page needs and what there was.
        qsizetype expected = 0;
        qsizetype actual = 0;

        [[nodiscard]] QString message() const;
    };

    /// The physics page. For Assetto Corsa only its part is read (AcPhysicsSize); the ACC fields after it stay zero.
    std::expected<Physics, ParseError> parsePhysics(QByteArrayView page, Game game);

    /// The static page. For Assetto Corsa only its part is read (AcStaticInfoSize); the ACC fields after it stay zero.
    std::expected<StaticInfo, ParseError> parseStaticInfo(QByteArrayView page, Game game);

    /// The graphics page of ACC.
    std::expected<AccGraphics, ParseError> parseAccGraphics(QByteArrayView page);

    /// The graphics page of Assetto Corsa.
    std::expected<AcGraphics, ParseError> parseAcGraphics(QByteArrayView page);
} // namespace AcData
