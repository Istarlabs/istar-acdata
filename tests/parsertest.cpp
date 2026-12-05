// SPDX-FileCopyrightText: 2026 Pascal Klose
// SPDX-License-Identifier: LGPL-3.0-or-later

#include "acdata/parser.h"

#include <QTest>

#include <cstring>

using namespace AcData;

namespace
{
    /// What a bridge maps: every page as a 2048-byte file, zero where the game writes nothing.
    constexpr int BridgePageSize = 2048;

    QByteArray page(int size = BridgePageSize)
    {
        return {size, '\0'};
    }

    /// The tests put their values in at offsets worked out by hand from Kunos' documentation (4-byte alignment, UTF-16
    /// text), so they check the layout the structs have and do not just repeat it.
    template <typename T>
    void put(QByteArray& data, int offset, T value)
    {
        std::memcpy(data.data() + offset, &value, sizeof(T));
    }

    void putText(QByteArray& data, int offset, const QString& text)
    {
        std::memcpy(data.data() + offset, text.utf16(), static_cast<std::size_t>(text.size()) * sizeof(char16_t));
    }
} // namespace

class ParserTest : public QObject // NOLINT(misc-use-internal-linkage): moc needs the class at file scope
{
    Q_OBJECT

private Q_SLOTS:
    void rejectsAPageThatIsTooShort()
    {
        const auto physics = parsePhysics(page(799), Game::AssettoCorsaCompetizione);

        QVERIFY(!physics.has_value());
        QCOMPARE(physics.error().expected, 800);
        QCOMPARE(physics.error().actual, 799);
        QVERIFY(physics.error().message().contains(QStringLiteral("800")));

        QVERIFY(!parseAccGraphics(page(1587)).has_value());
        QVERIFY(!parseAcGraphics(page(287)).has_value());
        QVERIFY(!parseStaticInfo(page(783), Game::AssettoCorsaCompetizione).has_value());
    }

    void acceptsTheExactSizeAndTheBridgesLargerPage()
    {
        QVERIFY(parsePhysics(page(800), Game::AssettoCorsaCompetizione).has_value());
        QVERIFY(parseAccGraphics(page(1588)).has_value());
        QVERIFY(parseStaticInfo(page(784), Game::AssettoCorsaCompetizione).has_value());
        QVERIFY(parsePhysics(page(), Game::AssettoCorsaCompetizione).has_value());
    }

    void readsThePhysicsOfAcc()
    {
        auto data = page();
        put(data, 0, qint32{4711});
        put(data, 4, 0.75F); // gas
        put(data, 16, qint32{4}); // gear
        put(data, 20, qint32{7350}); // rpm
        put(data, 28, 212.5F); // speedKmh
        put(data, 308, -0.25F); // finalFF
        put(data, 364, 0.5F); // clutch
        put(data, 576, 3.0F); // localVelocity.z
        put(data, 588, qint32{8650}); // currentMaxRpm
        put(data, 672, qint32{1}); // tcInAction
        put(data, 784, 0.125F); // kerbVibration
        put(data, 796, 0.875F); // absVibrations

        const auto physics = parsePhysics(data, Game::AssettoCorsaCompetizione);

        QVERIFY(physics.has_value());
        QCOMPARE(physics->packetId, 4711);
        QCOMPARE(physics->gas, 0.75F);
        QCOMPARE(physics->gear, 4);
        QCOMPARE(physics->rpm, 7350);
        QCOMPARE(physics->speedKmh, 212.5F);
        QCOMPARE(physics->finalFF, -0.25F);
        QCOMPARE(physics->clutch, 0.5F);
        QCOMPARE(physics->localVelocity.z, 3.0F);
        QCOMPARE(physics->currentMaxRpm, 8650);
        QCOMPARE(physics->tcInAction, 1);
        QCOMPARE(physics->kerbVibration, 0.125F);
        QCOMPARE(physics->absVibrations, 0.875F);
    }

    void readsOnlyItsOwnPartOfThePhysicsForAssettoCorsa()
    {
        auto data = page(580);
        put(data, 308, 0.5F); // finalFF

        const auto physics = parsePhysics(data, Game::AssettoCorsa);
        QVERIFY(physics.has_value());
        QCOMPARE(physics->finalFF, 0.5F);
        QVERIFY(!parsePhysics(data, Game::AssettoCorsaCompetizione).has_value());

        // Whatever lies after Assetto Corsa's part is not read as ACC's fields.
        auto bridged = page();
        put(bridged, 588, qint32{9000});
        QCOMPARE(parsePhysics(bridged, Game::AssettoCorsa)->currentMaxRpm, 0);
    }

    void readsTheGraphicsOfAcc()
    {
        auto data = page();
        put(data, 4, qint32{2}); // status
        put(data, 8, qint32{2}); // session
        putText(data, 12, QStringLiteral("1:43.210"));
        put(data, 148, qint32{103210}); // iBestTime
        putText(data, 176, QStringLiteral("dry_compound"));
        put(data, 252, qint32{24}); // activeCars
        put(data, 976, qint32{7}); // carId[0]
        put(data, 1216, qint32{7}); // playerCarId
        put(data, 1224, qint32{2}); // flag
        put(data, 1228, qint32{7}); // penalty
        put(data, 1268, qint32{3}); // tc
        put(data, 1280, qint32{2}); // abs
        put(data, 1360, qint32{-150}); // iDeltaLapTime
        putText(data, 1416, QStringLiteral("OPTIMUM"));
        put(data, 1488, 50400.0F); // clock
        put(data, 1556, qint32{2}); // trackGripStatus
        put(data, 1584, qint32{850}); // gapBehind

        const auto graphics = parseAccGraphics(data);

        QVERIFY(graphics.has_value());
        QCOMPARE(graphics->status, Status::Live);
        QCOMPARE(graphics->session, SessionType::Race);
        QCOMPARE(text(graphics->currentTime), QStringLiteral("1:43.210"));
        QCOMPARE(graphics->iBestTime, 103210);
        QCOMPARE(text(graphics->tyreCompound), QStringLiteral("dry_compound"));
        QCOMPARE(graphics->activeCars, 24);
        QCOMPARE(graphics->carId.front(), 7);
        QCOMPARE(graphics->playerCarId, 7);
        QCOMPARE(graphics->flag, FlagType::Yellow);
        QCOMPARE(graphics->penalty, PenaltyType::DriveThroughPitSpeeding);
        QCOMPARE(graphics->tc, 3);
        QCOMPARE(graphics->abs, 2);
        QCOMPARE(graphics->iDeltaLapTime, -150);
        QCOMPARE(text(graphics->trackStatus), QStringLiteral("OPTIMUM"));
        QCOMPARE(graphics->clock, 50400.0F);
        QCOMPARE(graphics->trackGripStatus, TrackGripStatus::Optimum);
        QCOMPARE(graphics->gapBehind, 850);
    }

    void readsTheGraphicsOfAssettoCorsa()
    {
        auto data = page();
        put(data, 4, qint32{3}); // status
        put(data, 248, 0.5F); // normalizedCarPosition
        put(data, 260, -12.5F); // carCoordinates.z
        put(data, 268, qint32{1}); // flag
        put(data, 284, qint32{1}); // mandatoryPitDone

        const auto graphics = parseAcGraphics(data);

        QVERIFY(graphics.has_value());
        QCOMPARE(graphics->status, Status::Pause);
        QCOMPARE(graphics->normalizedCarPosition, 0.5F);
        QCOMPARE(graphics->carCoordinates.z, -12.5F);
        QCOMPARE(graphics->flag, FlagType::Blue);
        QCOMPARE(graphics->mandatoryPitDone, 1);
    }

    void readsTheStaticPage()
    {
        auto data = page();
        putText(data, 0, QStringLiteral("1.9"));
        put(data, 64, qint32{30}); // numCars
        putText(data, 68, QStringLiteral("porsche_991ii_gt3_r"));
        putText(data, 134, QStringLiteral("spa"));
        put(data, 412, qint32{9250}); // maxRpm
        put(data, 416, 120.0F); // maxFuel
        putText(data, 524, QStringLiteral("layout")); // trackConfiguration
        put(data, 556, 1.5F); // ersMaxJ
        put(data, 644, qint32{1500}); // pitWindowEnd
        put(data, 648, qint32{1}); // isOnline
        putText(data, 718, QStringLiteral("WH"));

        const auto acc = parseStaticInfo(data, Game::AssettoCorsaCompetizione);

        QVERIFY(acc.has_value());
        QCOMPARE(text(acc->smVersion), QStringLiteral("1.9"));
        QCOMPARE(acc->numCars, 30);
        QCOMPARE(text(acc->carModel), QStringLiteral("porsche_991ii_gt3_r"));
        QCOMPARE(text(acc->track), QStringLiteral("spa"));
        QCOMPARE(acc->maxRpm, 9250);
        QCOMPARE(acc->maxFuel, 120.0F);
        QCOMPARE(text(acc->trackConfiguration), QStringLiteral("layout"));
        QCOMPARE(acc->ersMaxJ, 1.5F);
        QCOMPARE(acc->pitWindowEnd, 1500);
        QCOMPARE(acc->isOnline, 1);
        QCOMPARE(text(acc->wetTyresName), QStringLiteral("WH"));

        const auto ac = parseStaticInfo(data, Game::AssettoCorsa);
        QVERIFY(ac.has_value());
        QCOMPARE(ac->pitWindowEnd, 1500);
        QCOMPARE(ac->isOnline, 0);
    }

    void readsATextThatFillsItsWholeField()
    {
        const Text<3> field{u'a', u'b', u'c'};

        QCOMPARE(text(field), QStringLiteral("abc"));
    }
};

QTEST_GUILESS_MAIN(ParserTest)

#include "parsertest.moc"
