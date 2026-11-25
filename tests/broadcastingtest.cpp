// SPDX-FileCopyrightText: 2026 Pascal Klose
// SPDX-License-Identifier: LGPL-3.0-or-later

#include "acdata/broadcasting.h"

#include <QDataStream>
#include <QTest>

using namespace AcData::Broadcasting;
using AcData::ParseError;

namespace
{
    /// A datagram written field by field in the order of Kunos' SDK, so the tests check the order the parser reads.
    class Datagram
    {
    public:
        explicit Datagram(quint8 type) : m_stream(&m_data, QIODevice::WriteOnly)
        {
            m_stream.setByteOrder(QDataStream::LittleEndian);
            m_stream.setFloatingPointPrecision(QDataStream::SinglePrecision);
            m_stream << type;
        }

        template <typename T>
        Datagram& operator<<(T value)
        {
            m_stream << value;

            return *this;
        }

        Datagram& text(const QByteArray& utf8)
        {
            m_stream << static_cast<quint16>(utf8.size());
            m_stream.writeRawData(utf8.constData(), static_cast<int>(utf8.size()));

            return *this;
        }

        /// A lap with two splits.
        Datagram& lap(qint32 lapTimeMs, quint16 carIndex)
        {
            *this << lapTimeMs << carIndex << quint16{1} << quint8{2} << qint32{30000} << NoTime;

            return *this << quint8{1} << quint8{0} << quint8{0} << quint8{1};
        }

        [[nodiscard]] QByteArray bytes() const
        {
            return m_data;
        }

    private:
        QByteArray m_data;
        QDataStream m_stream;
    };

    template <typename T>
    T messageAs(const QByteArray& datagram)
    {
        const auto message = parseMessage(datagram);

        if (!message || !std::holds_alternative<T>(*message))
        {
            return {};
        }

        return std::get<T>(*message);
    }
} // namespace

class BroadcastingTest : public QObject // NOLINT(misc-use-internal-linkage): moc needs the class at file scope
{
    Q_OBJECT

private Q_SLOTS:
    void writesTheRequests()
    {
        // Type 1, protocol 4, "app", "pw", 250 ms, "" - the order of the SDK's RequestConnection.
        QCOMPARE(registerApplication(u"app", u"pw", 250, u""),
                 QByteArray::fromHex("01"
                                     "04"
                                     "0300617070"
                                     "02007077"
                                     "fa000000"
                                     "0000"));
        QCOMPARE(unregisterApplication(7), QByteArray::fromHex("0907000000"));
        QCOMPARE(requestEntryList(7), QByteArray::fromHex("0a07000000"));
        QCOMPARE(requestTrackData(7), QByteArray::fromHex("0b07000000"));
    }

    void readsTheRegistrationResult()
    {
        const auto result = messageAs<RegistrationResult>(
            (Datagram(1) << qint32{12} << quint8{1} << quint8{0}).text("no command password").bytes());

        QCOMPARE(result.connectionId, 12);
        QVERIFY(result.success);
        QVERIFY(result.readOnly);
        QCOMPARE(result.errorMessage, QStringLiteral("no command password"));
    }

    void readsTheRealtimeUpdate()
    {
        Datagram datagram(2);
        datagram << quint16{1} << quint16{2} << quint8{10} << quint8{5} << 60000.0F << 1800000.0F << qint32{3};
        datagram.text("set").text("camera").text("Broadcasting");
        datagram << quint8{1} << 1000.0F << 2000.0F; // a replay plays
        datagram << 50400.0F << qint8{22} << qint8{31} << quint8{3} << quint8{0} << quint8{1};
        datagram.lap(95123, 3);

        const auto update = messageAs<RealtimeUpdate>(datagram.bytes());

        QCOMPARE(update.eventIndex, quint16{1});
        QCOMPARE(update.sessionIndex, quint16{2});
        QCOMPARE(update.sessionType, SessionType::Race);
        QCOMPARE(update.phase, SessionPhase::Session);
        QCOMPARE(update.sessionTime, 60000.0F);
        QCOMPARE(update.focusedCarIndex, 3);
        QCOMPARE(update.currentHudPage, QStringLiteral("Broadcasting"));
        QVERIFY(update.isReplayPlaying);
        QCOMPARE(update.replayRemainingTime, 2000.0F);
        QCOMPARE(update.timeOfDay, 50400.0F);
        QCOMPARE(update.ambientTemp, qint8{22});
        QCOMPARE(update.trackTemp, qint8{31});
        QCOMPARE(update.clouds, quint8{3});
        QCOMPARE(update.wetness, quint8{1});
        QCOMPARE(update.bestSessionLap.lapTimeMs, 95123);
        QCOMPARE(update.bestSessionLap.carIndex, quint16{3});
        QCOMPARE(update.bestSessionLap.splits, (QList<qint32>{30000, NoTime}));
        QVERIFY(update.bestSessionLap.isInvalid);
        QVERIFY(update.bestSessionLap.isInlap);
        QVERIFY(!update.bestSessionLap.isOutlap);
    }

    void readsTheRealtimeUpdateWithoutAReplay()
    {
        Datagram datagram(2);
        datagram << quint16{0} << quint16{0} << quint8{0} << quint8{0} << 0.0F << 0.0F << qint32{0};
        datagram.text("").text("").text("");
        datagram << quint8{0}; // no replay: no replay times follow
        datagram << 3600.0F << qint8{-5} << qint8{0} << quint8{0} << quint8{0} << quint8{0};
        datagram.lap(NoTime, 0);

        const auto update = messageAs<RealtimeUpdate>(datagram.bytes());

        QVERIFY(!update.isReplayPlaying);
        QCOMPARE(update.timeOfDay, 3600.0F);
        QCOMPARE(update.ambientTemp, qint8{-5});
        QCOMPARE(update.bestSessionLap.lapTimeMs, NoTime);
    }

    void readsTheRealtimeCarUpdate()
    {
        Datagram datagram(3);
        datagram << quint16{4} << quint16{1} << quint8{2} << quint8{5}; // gear byte 5: fourth gear
        datagram << 1.5F << -2.5F << 0.25F << quint8{1} << quint16{243} << quint16{2} << quint16{1} << quint16{3};
        datagram << 0.75F << quint16{12} << qint32{-350};
        datagram.lap(101000, 4).lap(102000, 4).lap(45000, 4);

        const auto car = messageAs<RealtimeCarUpdate>(datagram.bytes());

        QCOMPARE(car.carIndex, quint16{4});
        QCOMPARE(car.driverIndex, quint16{1});
        QCOMPARE(car.driverCount, quint8{2});
        QCOMPARE(car.gear, 3);
        QCOMPARE(car.worldPosY, -2.5F);
        QCOMPARE(car.carLocation, CarLocation::Track);
        QCOMPARE(car.kmh, quint16{243});
        QCOMPARE(car.position, quint16{2});
        QCOMPARE(car.trackPosition, quint16{3});
        QCOMPARE(car.splinePosition, 0.75F);
        QCOMPARE(car.laps, quint16{12});
        QCOMPARE(car.delta, -350);
        QCOMPARE(car.lastLap.lapTimeMs, 102000);
        QCOMPARE(car.currentLap.lapTimeMs, 45000);
    }

    void readsTheEntryList()
    {
        const auto list = messageAs<EntryList>(
            (Datagram(4) << qint32{12} << quint16{3} << quint16{0} << quint16{1} << quint16{5}).bytes());

        QCOMPARE(list.connectionId, 12);
        QCOMPARE(list.carIndexes, (QList<quint16>{0, 1, 5}));
    }

    void readsACarOfTheEntryList()
    {
        Datagram datagram(6);
        datagram << quint16{5} << quint8{23};
        datagram.text("Team Ü");
        datagram << qint32{911} << quint8{1} << qint8{0} << quint16{2} << quint8{1};
        datagram.text("Anna").text("Müller").text("MUL") << quint8{2} << quint16{2};

        const auto car = messageAs<EntryListCar>(datagram.bytes());

        QCOMPARE(car.carIndex, quint16{5});
        QCOMPARE(car.carModelType, quint8{23});
        QCOMPARE(car.teamName, QStringLiteral("Team Ü"));
        QCOMPARE(car.raceNumber, 911);
        QCOMPARE(car.cupCategory, CupCategory::ProAm);
        QCOMPARE(car.nationality, quint16{2});
        QCOMPARE(car.drivers.size(), qsizetype{1});
        QCOMPARE(car.drivers.constFirst().lastName, QStringLiteral("Müller"));
        QCOMPARE(car.drivers.constFirst().shortName, QStringLiteral("MUL"));
        QCOMPARE(car.drivers.constFirst().category, DriverCategory::Gold);
    }

    void readsTheTrackDataAndIgnoresTheCameras()
    {
        Datagram datagram(5);
        datagram << qint32{12};
        datagram.text("Circuit de Spa-Francorchamps") << qint32{2} << qint32{7004};
        datagram << quint8{1};
        datagram.text("set1") << quint8{1};
        datagram.text("cam1") << quint8{0};

        const auto track = messageAs<TrackData>(datagram.bytes());

        QCOMPARE(track.trackName, QStringLiteral("Circuit de Spa-Francorchamps"));
        QCOMPARE(track.trackId, 2);
        QCOMPARE(track.trackMeters, 7004);
    }

    void readsABroadcastingEvent()
    {
        const auto event = messageAs<BroadcastingEvent>((Datagram(7) << quint8{5}).text("1:45.123").bytes() +
                                                        QByteArray::fromHex("e803000004000000"));

        QCOMPARE(event.type, EventType::LapCompleted);
        QCOMPARE(event.message, QStringLiteral("1:45.123"));
        QCOMPARE(event.timeMs, 1000);
        QCOMPARE(event.carIndex, 4);
    }

    void rejectsWhatIsNoMessage()
    {
        const auto empty = parseMessage(QByteArray());
        QVERIFY(!empty.has_value());
        QCOMPARE(empty.error().kind, ParseError::Kind::CutShort);

        const auto unknown = parseMessage(QByteArray::fromHex("2a00"));
        QVERIFY(!unknown.has_value());
        QCOMPARE(unknown.error().kind, ParseError::Kind::UnknownMessageType);
        QCOMPARE(unknown.error().expected, 42);

        // A registration result whose text claims 200 bytes and has 3.
        const auto cut = parseMessage(QByteArray::fromHex("01"
                                                          "0c000000"
                                                          "01"
                                                          "01"
                                                          "c800"
                                                          "616263"));
        QVERIFY(!cut.has_value());
        QCOMPARE(cut.error().kind, ParseError::Kind::CutShort);

        // A car list that claims more cars than it has.
        QVERIFY(!parseMessage((Datagram(4) << qint32{12} << quint16{3} << quint16{0}).bytes()).has_value());
    }
};

QTEST_GUILESS_MAIN(BroadcastingTest)

#include "broadcastingtest.moc"
