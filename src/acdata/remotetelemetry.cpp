// SPDX-FileCopyrightText: 2026 Pascal Klose
// SPDX-License-Identifier: LGPL-3.0-or-later

#include "acdata/remotetelemetry.h"

#include <array>
#include <cstring>
#include <type_traits>

namespace AcData
{
    namespace
    {
        template <typename T>
        RemoteTelemetryReply copyReply(QByteArrayView datagram)
        {
            static_assert(std::is_trivially_copyable_v<T> && std::is_standard_layout_v<T>);

            T value;
            std::memcpy(&value, datagram.data(), sizeof(T));

            return value;
        }
    } // namespace

    QByteArray handshaker(Operation operation)
    {
        const std::array<qint32, 3> fields{1, 1, static_cast<qint32>(operation)};

        QByteArray request(sizeof(fields), '\0');
        std::memcpy(request.data(), fields.data(), sizeof(fields));

        return request;
    }

    std::expected<RemoteTelemetryReply, ParseError> parseRemoteTelemetry(QByteArrayView datagram)
    {
        switch (static_cast<std::size_t>(datagram.size()))
        {
            case sizeof(HandshakerResponse):
                return copyReply<HandshakerResponse>(datagram);
            case sizeof(RtCarInfo):
                return copyReply<RtCarInfo>(datagram);
            case sizeof(RtLap):
                return copyReply<RtLap>(datagram);
            default:
                return std::unexpected(
                    ParseError{.kind = ParseError::Kind::UnknownSize, .expected = 0, .actual = datagram.size()});
        }
    }
} // namespace AcData
