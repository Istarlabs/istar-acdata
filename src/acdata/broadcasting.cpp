// SPDX-FileCopyrightText: 2026 Pascal Klose
// SPDX-License-Identifier: LGPL-3.0-or-later

#include "acdata/broadcasting.h"

#include <QDataStream>
#include <QIODevice>

#include <limits>
#include <optional>
#include <type_traits>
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

        /// Little-endian reads that may run past the end; ok() says afterwards whether every one of them was there.
        class Reader
        {
        public:
            explicit Reader(const QByteArray& data) : m_stream(data)
            {
                m_stream.setByteOrder(QDataStream::LittleEndian);
                m_stream.setFloatingPointPrecision(QDataStream::SinglePrecision);
            }

            template <typename T>
            T read()
            {
                T value{};
                m_stream >> value;

                return value;
            }

            template <typename Enum>
            Enum readEnum()
            {
                return static_cast<Enum>(read<std::underlying_type_t<Enum>>());
            }

            bool readFlag()
            {
                return read<quint8>() != 0;
            }

            /// A 16-bit length, then that many UTF-8 bytes.
            QString readText()
            {
                const auto length = read<quint16>();
                QByteArray bytes(length, '\0');

                if (m_stream.readRawData(bytes.data(), length) != length)
                {
                    m_stream.setStatus(QDataStream::ReadPastEnd);
                }

                return QString::fromUtf8(bytes);
            }

            Lap readLap()
            {
                Lap lap;
                lap.lapTimeMs = read<qint32>();
                lap.carIndex = read<quint16>();
                lap.driverIndex = read<quint16>();

                const auto splitCount = read<quint8>();

                for (quint8 split = 0; split < splitCount && ok(); ++split)
                {
                    lap.splits.append(read<qint32>());
                }

                lap.isInvalid = readFlag();
                lap.isValidForBest = readFlag();
                lap.isOutlap = readFlag();
                lap.isInlap = readFlag();

                return lap;
            }

            [[nodiscard]] bool ok() const
            {
                return m_stream.status() == QDataStream::Ok;
            }

        private:
            QDataStream m_stream;
        };

        RegistrationResult readRegistrationResult(Reader& reader)
        {
            RegistrationResult result;
            result.connectionId = reader.read<qint32>();
            result.success = reader.readFlag();
            // The SDK reads this byte as "commands accepted": 0 means read-only.
            result.readOnly = !reader.readFlag();
            result.errorMessage = reader.readText();

            return result;
        }

        RealtimeUpdate readRealtimeUpdate(Reader& reader)
        {
            RealtimeUpdate update;
            update.eventIndex = reader.read<quint16>();
            update.sessionIndex = reader.read<quint16>();
            update.sessionType = reader.readEnum<SessionType>();
            update.phase = reader.readEnum<SessionPhase>();
            update.sessionTime = reader.read<float>();
            update.sessionEndTime = reader.read<float>();
            update.focusedCarIndex = reader.read<qint32>();
            update.activeCameraSet = reader.readText();
            update.activeCamera = reader.readText();
            update.currentHudPage = reader.readText();
            update.isReplayPlaying = reader.readFlag();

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
            update.bestSessionLap = reader.readLap();

            return update;
        }

        RealtimeCarUpdate readRealtimeCarUpdate(Reader& reader)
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
            update.bestSessionLap = reader.readLap();
            update.lastLap = reader.readLap();
            update.currentLap = reader.readLap();

            return update;
        }

        EntryList readEntryList(Reader& reader)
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

        EntryListCar readEntryListCar(Reader& reader)
        {
            EntryListCar car;
            car.carIndex = reader.read<quint16>();
            car.carModelType = reader.read<quint8>();
            car.teamName = reader.readText();
            car.raceNumber = reader.read<qint32>();
            car.cupCategory = reader.readEnum<CupCategory>();
            car.currentDriverIndex = reader.read<qint8>();
            car.nationality = reader.read<quint16>();

            const auto driverCount = reader.read<quint8>();

            for (quint8 index = 0; index < driverCount && reader.ok(); ++index)
            {
                Driver driver;
                driver.firstName = reader.readText();
                driver.lastName = reader.readText();
                driver.shortName = reader.readText();
                driver.category = reader.readEnum<DriverCategory>();
                driver.nationality = reader.read<quint16>();
                car.drivers.append(driver);
            }

            return car;
        }

        TrackData readTrackData(Reader& reader)
        {
            TrackData track;
            track.connectionId = reader.read<qint32>();
            track.trackName = reader.readText();
            track.trackId = reader.read<qint32>();
            track.trackMeters = reader.read<qint32>();

            return track;
        }

        BroadcastingEvent readBroadcastingEvent(Reader& reader)
        {
            BroadcastingEvent event;
            event.type = reader.readEnum<EventType>();
            event.message = reader.readText();
            event.timeMs = reader.read<qint32>();
            event.carIndex = reader.read<qint32>();

            return event;
        }

        std::optional<Message> readBody(InboundType type, Reader& reader)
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
        Reader reader(data);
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
