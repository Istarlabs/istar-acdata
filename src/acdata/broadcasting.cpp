// SPDX-FileCopyrightText: 2026 Pascal Klose
// SPDX-License-Identifier: LGPL-3.0-or-later

#include "acdata/broadcasting.h"

#include <istar/core/bytereader.h>

#include <QDataStream>
#include <QIODevice>

#include <limits>
#include <optional>
#include <utility>

namespace AcData::Broadcasting
{
    namespace
    {
        enum class InboundType : quint8
        {
            RegistrationResult = 1,
            RealtimeUpdate = 2,
            RealtimeCarUpdate = 3,
            EntryList = 4,
            TrackData = 5,
            EntryListCar = 6,
            BroadcastingEvent = 7,
        };

        enum class OutboundType : quint8
        {
            RegisterCommandApplication = 1,
            UnregisterCommandApplication = 9,
            RequestEntryList = 10,
            RequestTrackData = 11,
        };

        /// The messages are read with Istar::ByteReader, whose reads may run past the end: ok() says afterwards
        /// whether every one of them was there.
        using Istar::ByteReader;

        /// A 16-bit length, then that many UTF-8 bytes.
        QString readText(ByteReader& reader)
        {
            return reader.readPrefixedUtf8<quint16>();
        }

        Lap readLap(ByteReader& reader)
        {
            Lap lap;
            lap.lapTimeMs = reader.read<qint32>();
            lap.carIndex = reader.read<quint16>();
            lap.driverIndex = reader.read<quint16>();

            const auto splitCount = reader.read<quint8>();

            for (quint8 split = 0; split < splitCount && reader.ok(); ++split)
            {
                lap.splits.append(reader.read<qint32>());
            }

            lap.isInvalid = reader.readBool();
            lap.isValidForBest = reader.readBool();
            lap.isOutlap = reader.readBool();
            lap.isInlap = reader.readBool();

            return lap;
        }

        RegistrationResult readRegistrationResult(ByteReader& reader)
        {
            RegistrationResult result;
            result.connectionId = reader.read<qint32>();
            result.success = reader.readBool();
            // The SDK reads this byte as "commands accepted": 0 means read-only.
            result.readOnly = !reader.readBool();
            result.errorMessage = readText(reader);

            return result;
        }

        RealtimeUpdate readRealtimeUpdate(ByteReader& reader)
        {
            RealtimeUpdate update;
            update.eventIndex = reader.read<quint16>();
            update.sessionIndex = reader.read<quint16>();
            update.sessionType = reader.readEnum<SessionType>();
            update.phase = reader.readEnum<SessionPhase>();
            update.sessionTime = reader.read<float>();
            update.sessionEndTime = reader.read<float>();
            update.focusedCarIndex = reader.read<qint32>();
            update.activeCameraSet = readText(reader);
            update.activeCamera = readText(reader);
            update.currentHudPage = readText(reader);
            update.isReplayPlaying = reader.readBool();

            if (update.isReplayPlaying)
            {
                update.replaySessionTime = reader.read<float>();
                update.replayRemainingTime = reader.read<float>();
            }

            update.timeOfDay = reader.read<float>();
            update.ambientTemp = reader.read<qint8>();
            update.trackTemp = reader.read<qint8>();
            update.clouds = reader.read<quint8>();
            update.rainLevel = reader.read<quint8>();
            update.wetness = reader.read<quint8>();
            update.bestSessionLap = readLap(reader);

            return update;
        }

        RealtimeCarUpdate readRealtimeCarUpdate(ByteReader& reader)
        {
            RealtimeCarUpdate update;
            update.carIndex = reader.read<quint16>();
            update.driverIndex = reader.read<quint16>();
            update.driverCount = reader.read<quint8>();
            update.gear = reader.read<quint8>() - 2;
            update.worldPosX = reader.read<float>();
            update.worldPosY = reader.read<float>();
            update.yaw = reader.read<float>();
            update.carLocation = reader.readEnum<CarLocation>();
            update.kmh = reader.read<quint16>();
            update.position = reader.read<quint16>();
            update.cupPosition = reader.read<quint16>();
            update.trackPosition = reader.read<quint16>();
            update.splinePosition = reader.read<float>();
            update.laps = reader.read<quint16>();
            update.delta = reader.read<qint32>();
            update.bestSessionLap = readLap(reader);
            update.lastLap = readLap(reader);
            update.currentLap = readLap(reader);

            return update;
        }

        EntryList readEntryList(ByteReader& reader)
        {
            EntryList list;
            list.connectionId = reader.read<qint32>();

            const auto count = reader.read<quint16>();

            for (quint16 car = 0; car < count && reader.ok(); ++car)
            {
                list.carIndexes.append(reader.read<quint16>());
            }

            return list;
        }

        EntryListCar readEntryListCar(ByteReader& reader)
        {
            EntryListCar car;
            car.carIndex = reader.read<quint16>();
            car.carModelType = reader.read<quint8>();
            car.teamName = readText(reader);
            car.raceNumber = reader.read<qint32>();
            car.cupCategory = reader.readEnum<CupCategory>();
            car.currentDriverIndex = reader.read<qint8>();
            car.nationality = reader.read<quint16>();

            const auto driverCount = reader.read<quint8>();

            for (quint8 index = 0; index < driverCount && reader.ok(); ++index)
            {
                Driver driver;
                driver.firstName = readText(reader);
                driver.lastName = readText(reader);
                driver.shortName = readText(reader);
                driver.category = reader.readEnum<DriverCategory>();
                driver.nationality = reader.read<quint16>();
                car.drivers.append(driver);
            }

            return car;
        }

        TrackData readTrackData(ByteReader& reader)
        {
            TrackData track;
            track.connectionId = reader.read<qint32>();
            track.trackName = readText(reader);
            track.trackId = reader.read<qint32>();
            track.trackMeters = reader.read<qint32>();

            return track;
        }

        BroadcastingEvent readBroadcastingEvent(ByteReader& reader)
        {
            BroadcastingEvent event;
            event.type = reader.readEnum<EventType>();
            event.message = readText(reader);
            event.timeMs = reader.read<qint32>();
            event.carIndex = reader.read<qint32>();

            return event;
        }

        std::optional<Message> readBody(InboundType type, ByteReader& reader)
        {
            switch (type)
            {
                case InboundType::RegistrationResult:
                    return readRegistrationResult(reader);
                case InboundType::RealtimeUpdate:
                    return readRealtimeUpdate(reader);
                case InboundType::RealtimeCarUpdate:
                    return readRealtimeCarUpdate(reader);
                case InboundType::EntryList:
                    return readEntryList(reader);
                case InboundType::TrackData:
                    return readTrackData(reader);
                case InboundType::EntryListCar:
                    return readEntryListCar(reader);
                case InboundType::BroadcastingEvent:
                    return readBroadcastingEvent(reader);
            }

            return std::nullopt;
        }

        /// A request: the type byte, then whatever the caller writes.
        class Request
        {
        public:
            explicit Request(OutboundType type) : m_stream(&m_data, QIODevice::WriteOnly)
            {
                m_stream.setByteOrder(QDataStream::LittleEndian);
                m_stream << static_cast<quint8>(type);
            }

            template <typename T>
            Request& operator<<(T value)
            {
                m_stream << value;

                return *this;
            }

            /// A 16-bit length, then the UTF-8 bytes. A text longer than 65535 bytes is cut there.
            Request& text(QStringView value)
            {
                const QByteArray bytes = value.toUtf8().left(std::numeric_limits<quint16>::max());
                m_stream << static_cast<quint16>(bytes.size());
                m_stream.writeRawData(bytes.constData(), static_cast<int>(bytes.size()));

                return *this;
            }

            [[nodiscard]] QByteArray bytes() const
            {
                return m_data;
            }

        private:
            QByteArray m_data;
            QDataStream m_stream;
        };
    } // namespace

    std::expected<Message, ParseError> parseMessage(QByteArrayView datagram)
    {
        const QByteArray data = datagram.toByteArray();
        ByteReader reader(data);
        const auto typeByte = reader.read<quint8>();

        if (!reader.ok())
        {
            return std::unexpected(ParseError{.kind = ParseError::Kind::CutShort, .expected = 0, .actual = 0});
        }

        auto message = readBody(static_cast<InboundType>(typeByte), reader);

        if (!message)
        {
            return std::unexpected(
                ParseError{.kind = ParseError::Kind::UnknownMessageType, .expected = typeByte, .actual = data.size()});
        }

        if (!reader.ok())
        {
            return std::unexpected(
                ParseError{.kind = ParseError::Kind::CutShort, .expected = 0, .actual = data.size()});
        }

        return *std::move(message);
    }

    QByteArray registerApplication(QStringView displayName, QStringView connectionPassword, qint32 updateIntervalMs,
                                   QStringView commandPassword)
    {
        Request request(OutboundType::RegisterCommandApplication);
        request << ProtocolVersion;
        request.text(displayName).text(connectionPassword) << updateIntervalMs;
        request.text(commandPassword);

        return request.bytes();
    }

    QByteArray unregisterApplication(qint32 connectionId)
    {
        return (Request(OutboundType::UnregisterCommandApplication) << connectionId).bytes();
    }

    QByteArray requestEntryList(qint32 connectionId)
    {
        return (Request(OutboundType::RequestEntryList) << connectionId).bytes();
    }

    QByteArray requestTrackData(qint32 connectionId)
    {
        return (Request(OutboundType::RequestTrackData) << connectionId).bytes();
    }
} // namespace AcData::Broadcasting
