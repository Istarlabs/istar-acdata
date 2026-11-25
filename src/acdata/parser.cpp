// SPDX-FileCopyrightText: 2026 Pascal Klose
// SPDX-License-Identifier: LGPL-3.0-or-later

#include "acdata/parser.h"

#include "acdata/evo.h"

#include <cstring>
#include <type_traits>

namespace AcData
{
    namespace
    {
        /// The first `size` bytes of the page, copied over a zeroed T. The structs are the games' layout, so a copy is
        /// the whole read.
        template <typename T>
        std::expected<T, ParseError> copyPage(QByteArrayView page, std::size_t size = sizeof(T))
        {
            static_assert(std::is_trivially_copyable_v<T> && std::is_standard_layout_v<T>);

            if (page.size() < static_cast<qsizetype>(size))
            {
                return std::unexpected(ParseError{.kind = ParseError::Kind::TooShort,
                                                  .expected = static_cast<qsizetype>(size),
                                                  .actual = page.size()});
            }

            T value;
            std::memcpy(&value, page.data(), size);

            return value;
        }
    } // namespace

    QString ParseError::message() const
    {
        switch (kind)
        {
            case Kind::TooShort:
                return QStringLiteral("The page has %1 bytes; it needs at least %2.").arg(actual).arg(expected);
            case Kind::UnknownSize:
                return QStringLiteral("No reply of Assetto Corsa's remote telemetry has %1 bytes.").arg(actual);
            case Kind::CutShort:
                return QStringLiteral("The broadcasting message ends early, after %1 bytes.").arg(actual);
            case Kind::UnknownMessageType:
                return QStringLiteral("ACC sends no broadcasting message of type %1.").arg(expected);
        }

        return {};
    }

    std::expected<Physics, ParseError> parsePhysics(QByteArrayView page, Game game)
    {
        return copyPage<Physics>(page, game == Game::AssettoCorsa ? AcPhysicsSize : sizeof(Physics));
    }

    std::expected<StaticInfo, ParseError> parseStaticInfo(QByteArrayView page, Game game)
    {
        return copyPage<StaticInfo>(page, game == Game::AssettoCorsa ? AcStaticInfoSize : sizeof(StaticInfo));
    }

    std::expected<AccGraphics, ParseError> parseAccGraphics(QByteArrayView page)
    {
        return copyPage<AccGraphics>(page);
    }

    std::expected<AcGraphics, ParseError> parseAcGraphics(QByteArrayView page)
    {
        return copyPage<AcGraphics>(page);
    }

    std::expected<EvoGraphics, ParseError> parseEvoGraphics(QByteArrayView page)
    {
        return copyPage<EvoGraphics>(page);
    }

    std::expected<EvoStaticInfo, ParseError> parseEvoStaticInfo(QByteArrayView page)
    {
        return copyPage<EvoStaticInfo>(page);
    }
} // namespace AcData
