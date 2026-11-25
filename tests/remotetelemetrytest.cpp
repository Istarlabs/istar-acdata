// SPDX-FileCopyrightText: 2026 Pascal Klose
// SPDX-License-Identifier: LGPL-3.0-or-later

#include "acdata/remotetelemetry.h"

#include <QTest>

#include <cstring>

using namespace AcData;

namespace
{
    /// The tests put their values in at offsets worked out by hand from the documentation (C's natural alignment,
    /// UTF-16 text), so they check the layout the structs have and do not just repeat it.
    template <typename T>
    void put(QByteArray& data, int offset, T value)
    {
        std::memcpy(data.data() + offset, &value, sizeof(T));
    }

    void putText(QByteArray& data, int offset, const QString& text)
    {
        std::memcpy(data.data() + offset, text.utf16(), static_cast<std::size_t>(text.size()) * sizeof(char16_t));
    }

    template <typename T>
    T replyAs(const QByteArray& datagram)
    {
        const auto reply = parseRemoteTelemetry(datagram);

        if (!reply || !std::holds_alternative<T>(*reply))
        {
            return {};
        }

        return std::get<T>(*reply);
    }
} // namespace

class RemoteTelemetryTest : public QObject // NOLINT(misc-use-internal-linkage): moc needs the class at file scope
{
    Q_OBJECT

private Q_SLOTS:
    void buildsTheHandshaker()
    {
        const QByteArray request = handshaker(Operation::SubscribeUpdate);

        QCOMPARE(request, QByteArray::fromHex("010000000100000001000000"));
        QCOMPARE(handshaker(Operation::Dismiss).right(4), QByteArray::fromHex("03000000"));
    }

    void tellsTheRepliesApartBySize()
    {
        QVERIFY(std::holds_alternative<HandshakerResponse>(*parseRemoteTelemetry(QByteArray(408, '\0'))));
        QVERIFY(std::holds_alternative<RtCarInfo>(*parseRemoteTelemetry(QByteArray(328, '\0'))));
        QVERIFY(std::holds_alternative<RtLap>(*parseRemoteTelemetry(QByteArray(212, '\0'))));

        const auto unknown = parseRemoteTelemetry(QByteArray(800, '\0'));
        QVERIFY(!unknown.has_value());
        QCOMPARE(unknown.error().kind, ParseError::Kind::UnknownSize);
        QCOMPARE(unknown.error().actual, 800);
        QVERIFY(unknown.error().message().contains(QStringLiteral("800")));
    }

    void readsTheHandshakerResponse()
    {
        QByteArray data(408, '\0');
        putText(data, 0, QStringLiteral("ks_mazda_mx5_cup"));
        putText(data, 100, QStringLiteral("Driver"));
        put(data, 200, qint32{4242});
        put(data, 204, qint32{1});
        putText(data, 208, QStringLiteral("magione"));
        putText(data, 308, QStringLiteral("layout"));

        const auto response = replyAs<HandshakerResponse>(data);

        QCOMPARE(text(response.carName), QStringLiteral("ks_mazda_mx5_cup"));
        QCOMPARE(text(response.driverName), QStringLiteral("Driver"));
        QCOMPARE(response.identifier, 4242);
        QCOMPARE(response.version, 1);
        QCOMPARE(text(response.trackName), QStringLiteral("magione"));
        QCOMPARE(text(response.trackConfig), QStringLiteral("layout"));
    }

    void readsTheCarInfo()
    {
        QByteArray data(328, '\0');
        put(data, 0, 'a');
        put(data, 4, qint32{328});
        put(data, 8, 123.5F); // speedKmh
        put(data, 20, quint8{1}); // isAbsEnabled
        put(data, 24, quint8{1}); // isInPit
        put(data, 25, quint8{1}); // isEngineLimiterOn
        put(data, 28, 1.5F); // accGVertical
        put(data, 40, qint32{61234}); // lapTime
        put(data, 52, qint32{3}); // lapCount
        put(data, 56, 0.8F); // gas
        put(data, 68, 6500.0F); // engineRpm
        put(data, 72, -0.25F); // steer
        put(data, 76, qint32{4}); // gear
        put(data, 84, 10.0F); // wheelAngularSpeed[0]
        put(data, 304, 0.05F); // suspensionHeight[3]
        put(data, 308, 0.5F); // carPositionNormalized
        put(data, 324, -7.0F); // carCoordinates.z

        const auto car = replyAs<RtCarInfo>(data);

        QCOMPARE(car.identifier, 'a');
        QCOMPARE(car.size, 328);
        QCOMPARE(car.speedKmh, 123.5F);
        QCOMPARE(car.isAbsEnabled, quint8{1});
        QCOMPARE(car.isInPit, quint8{1});
        QCOMPARE(car.isEngineLimiterOn, quint8{1});
        QCOMPARE(car.accGVertical, 1.5F);
        QCOMPARE(car.lapTime, 61234);
        QCOMPARE(car.lapCount, 3);
        QCOMPARE(car.gas, 0.8F);
        QCOMPARE(car.engineRpm, 6500.0F);
        QCOMPARE(car.steer, -0.25F);
        QCOMPARE(car.gear, 4);
        QCOMPARE(car.wheelAngularSpeed.front(), 10.0F);
        QCOMPARE(car.suspensionHeight.back(), 0.05F);
        QCOMPARE(car.carPositionNormalized, 0.5F);
        QCOMPARE(car.carCoordinates.z, -7.0F);
    }

    void readsTheLap()
    {
        QByteArray data(212, '\0');
        put(data, 0, qint32{2});
        put(data, 4, qint32{5});
        putText(data, 8, QStringLiteral("Driver"));
        putText(data, 108, QStringLiteral("ks_mazda_mx5_cup"));
        put(data, 208, qint32{98765});

        const auto lap = replyAs<RtLap>(data);

        QCOMPARE(lap.carIdentifierNumber, 2);
        QCOMPARE(lap.lap, 5);
        QCOMPARE(text(lap.driverName), QStringLiteral("Driver"));
        QCOMPARE(text(lap.carName), QStringLiteral("ks_mazda_mx5_cup"));
        QCOMPARE(lap.time, 98765);
    }
};

QTEST_GUILESS_MAIN(RemoteTelemetryTest)

#include "remotetelemetrytest.moc"
