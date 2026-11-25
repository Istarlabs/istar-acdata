// SPDX-FileCopyrightText: 2026 Pascal Klose
// SPDX-License-Identifier: LGPL-3.0-or-later

#pragma once

#include "acdata/pages.h"

#include <QByteArrayView>
#include <QString>

#include <expected>

namespace AcData
{
    /// Why the bytes are not what was asked for. An application that translates its messages switches over the kind;
    /// message() is the English text.
    struct ParseError
    {
        enum class Kind
        {
            /// A page with fewer bytes than the game writes. More is fine - a bridge maps a page as a larger file
            /// (simshmbridge: 2048 bytes) and leaves the rest zero.
            TooShort,
            /// A UDP datagram of a size none of the game's replies has.
            UnknownSize,
            /// A broadcasting message that ends before its last field.
            CutShort,
            /// A broadcasting message whose first byte is no message type ACC sends; in expected.
            UnknownMessageType,
        };

        Kind kind = Kind::TooShort;
        /// TooShort: what the page needs. UnknownMessageType: the type byte. Otherwise 0.
        qsizetype expected = 0;
        /// The size there was.
        qsizetype actual = 0;

        [[nodiscard]] QString message() const;
    };

    /// The physics page. For Assetto Corsa only its part is read (AcPhysicsSize); the ACC fields after it stay zero.
    std::expected<Physics, ParseError> parsePhysics(QByteArrayView page, Game game);

    /// The static page of Assetto Corsa or ACC. For Assetto Corsa only its part is read (AcStaticInfoSize); the ACC
    /// fields after it stay zero. EVO's static page has a layout of its own: parseEvoStaticInfo() in evo.h.
    std::expected<StaticInfo, ParseError> parseStaticInfo(QByteArrayView page, Game game);

    /// The graphics page of ACC.
    std::expected<AccGraphics, ParseError> parseAccGraphics(QByteArrayView page);

    /// The graphics page of Assetto Corsa.
    std::expected<AcGraphics, ParseError> parseAcGraphics(QByteArrayView page);
} // namespace AcData
