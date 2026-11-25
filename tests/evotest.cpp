// SPDX-FileCopyrightText: 2026 Pascal Klose
// SPDX-License-Identifier: LGPL-3.0-or-later

#include "acdata/evo.h"
#include "acdata/names.h"

#include <QTest>

#include <cstring>

using namespace AcData;

namespace
{
    /// The tests put their values in at offsets worked out by hand from the C header (4-byte packing, single-byte
    /// text), so they check the layout the structs have and do not just repeat it.
    template <typename T>
    void put(QByteArray& data, int offset, T value)
    {
        std::memcpy(data.data() + offset, &value, sizeof(T));
    }

    void putText(QByteArray& data, int offset, const QByteArray& text)
    {
        std::memcpy(data.data() + offset, text.constData(), static_cast<std::size_t>(text.size()));
    }
} // namespace

class EvoTest : public QObject // NOLINT(misc-use-internal-linkage): moc needs the class at file scope
{
    Q_OBJECT

private Q_SLOTS:
    void rejectsAPageThatIsTooShort()
    {
        QVERIFY(!parseEvoGraphics(QByteArray(4899, '\0')).has_value());
        QVERIFY(!parseEvoStaticInfo(QByteArray(207, '\0')).has_value());
        QVERIFY(!parsePhysics(QByteArray(799, '\0'), Game::AssettoCorsaEvo).has_value());
        QVERIFY(parseEvoGraphics(QByteArray(8192, '\0')).has_value());
    }

    void readsThePhysicsWithEvosOwnFields()
    {
        QByteArray data(800, '\0');
        put(data, 12, 45.5F); // fuel, litres
        put(data, 588, qint32{8200}); // currentMaxRpm, an int in EVO
        put(data, 716, 900.0F); // brake torque, front left
        put(data, 792, 0.25F); // road vibrations

        const auto physics = parsePhysics(data, Game::AssettoCorsaEvo);

        QVERIFY(physics.has_value());
        QCOMPARE(physics->fuel, 45.5F);
        QCOMPARE(evoCurrentMaxRpm(*physics), 8200);
        QCOMPARE(physics->brakePressure.front(), 900.0F);
        QCOMPARE(physics->gVibrations, 0.25F);
    }

    void readsTheGraphics()
    {
        QByteArray data(4900, '\0');
        put(data, 4, qint32{2}); // status
        put(data, 8, quint64{0x1122334455667788ULL}); // focusedCarId.a, 4-byte aligned
        put(data, 32, quint64{42}); // playerCarId.b
        put(data, 40, quint16{7400}); // rpm
        put(data, 43, quint8{1}); // isChangeUpRpm
        put(data, 58, qint16{231}); // displaySpeedKmh
        put(data, 68, qint16{5}); // gearInt
        put(data, 72, 0.9F); // rpmPercent
        put(data, 96, 0.75F); // ffbStrength
        put(data, 116, qint8{88}); // waterTemperatureC
        put(data, 120, 105.0F); // oilTemperatureC
        put(data, 156, qint32{-135}); // steerDegrees
        put(data, 188, qint32{83456}); // currentLapTimeMs
        put(data, 216, qint32{550}); // currentBhp
        put(data, 224, quint8{1}); // tyreLf.lock
        put(data, 228, 27.5F); // tyreLf.tyrePressure
        putText(data, 256, "SOFT"); // tyreLf.tyreCompoundFront
        put(data, 324, 0.5F); // tyreLf.tyreNormalizedPressure
        put(data, 996, 28.0F); // tyreRr.tyrePressure (tyreRr at 988)
        put(data, 1244, 0.25F); // npos
        put(data, 1260, 0.5F); // carDamage.damageFront
        put(data, 1388, qint32{4}); // carLocation
        put(data, 1392, qint8{-1}); // pitInfo.damage
        put(data, 1491, qint8{2}); // instrumentation.wiperLevel
        put(data, 1872, qint8{3}); // electronics.tcLevel
        put(data, 1880, 0.56F); // electronics.brakeBias
        put(data, 2388, quint32{2}); // currentPos
        put(data, 2404, qint32{5}); // flag
        put(data, 2416, qint32{1}); // engineType
        putText(data, 2422, "QUAL"); // performanceModeName
        put(data, 2524, qint32{600000}); // sessionState.timeLeftMs
        put(data, 2849, quint8{1}); // timingState.isInvalid
        put(data, 3016, qint32{144}); // playerFpsAvg
        putText(data, 3086, "ks_porsche_992_gt3"); // carModel
        put(data, 3121, quint8{1}); // isValidLap
        put(data, 3132, 12.5F); // carCoordinates[0].z
        put(data, 3844, 1.25F); // gapAhead
        put(data, 3852, quint8{20}); // activeCars
        put(data, 3872, 0.5F); // assistsState.autoSteer
        put(data, 3928, 100.0F); // maxFuel
        put(data, 4892, quint64{99}); // carIds[59].b

        const auto graphics = parseEvoGraphics(data);

        QVERIFY(graphics.has_value());
        QCOMPARE(graphics->status, Status::Live);
        // Copied out: QCOMPARE takes references, and a packed quint64 may only be read by value.
        const quint64 focusedCarIdA = graphics->focusedCarId.a;
        const quint64 playerCarIdB = graphics->playerCarId.b;
        const quint64 lastCarIdB = graphics->carIds.back().b;
        QCOMPARE(focusedCarIdA, quint64{0x1122334455667788ULL});
        QCOMPARE(playerCarIdB, quint64{42});
        QCOMPARE(lastCarIdB, quint64{99});
        QCOMPARE(graphics->rpm, quint16{7400});
        QCOMPARE(graphics->isChangeUpRpm, quint8{1});
        QCOMPARE(graphics->displaySpeedKmh, qint16{231});
        QCOMPARE(graphics->gearInt, qint16{5});
        QCOMPARE(graphics->rpmPercent, 0.9F);
        QCOMPARE(graphics->ffbStrength, 0.75F);
        QCOMPARE(graphics->waterTemperatureC, qint8{88});
        QCOMPARE(graphics->oilTemperatureC, 105.0F);
        QCOMPARE(graphics->steerDegrees, -135);
        QCOMPARE(graphics->currentLapTimeMs, 83456);
        QCOMPARE(graphics->currentBhp, 550);
        QCOMPARE(graphics->tyreLf.lock, quint8{1});
        QCOMPARE(graphics->tyreLf.tyrePressure, 27.5F);
        QCOMPARE(text(graphics->tyreLf.tyreCompoundFront), QStringLiteral("SOFT"));
        QCOMPARE(graphics->tyreLf.tyreNormalizedPressure, 0.5F);
        QCOMPARE(graphics->tyreRr.tyrePressure, 28.0F);
        QCOMPARE(graphics->npos, 0.25F);
        QCOMPARE(graphics->carDamage.damageFront, 0.5F);
        QCOMPARE(graphics->carLocation, EvoCarLocation::Track);
        QCOMPARE(graphics->pitInfo.damage, qint8{-1});
        QCOMPARE(graphics->instrumentation.wiperLevel, qint8{2});
        QCOMPARE(graphics->electronics.tcLevel, qint8{3});
        QCOMPARE(graphics->electronics.brakeBias, 0.56F);
        QCOMPARE(graphics->currentPos, quint32{2});
        QCOMPARE(graphics->flag, EvoFlagType::Yellow);
        QCOMPARE(graphics->engineType, EvoEngineType::ElectricMotor);
        QCOMPARE(text(graphics->performanceModeName), QStringLiteral("QUAL"));
        QCOMPARE(graphics->sessionState.timeLeftMs, 600000);
        QCOMPARE(graphics->timingState.isInvalid, quint8{1});
        QCOMPARE(graphics->playerFpsAvg, 144);
        QCOMPARE(text(graphics->carModel), QStringLiteral("ks_porsche_992_gt3"));
        QCOMPARE(graphics->isValidLap, quint8{1});
        QCOMPARE(graphics->carCoordinates.front().z, 12.5F);
        QCOMPARE(graphics->gapAhead, 1.25F);
        QCOMPARE(graphics->activeCars, quint8{20});
        QCOMPARE(graphics->assistsState.autoSteer, 0.5F);
        QCOMPARE(graphics->maxFuel, 100.0F);
    }

    void readsTheStaticPage()
    {
        QByteArray data(208, '\0');
        putText(data, 0, "1.1");
        putText(data, 15, "0.9.1");
        put(data, 32, qint32{1}); // session
        putText(data, 36, "Race 1");
        put(data, 69, quint8{3}); // eventId
        put(data, 72, qint32{2}); // startingGrip
        put(data, 76, 21.5F); // startingAmbientTemperatureC
        put(data, 86, quint8{1}); // isOnline
        put(data, 88, qint32{3}); // numberOfSessions
        putText(data, 92, "Italy");
        put(data, 128, 11.25F); // longitude
        putText(data, 136, "imola");
        putText(data, 169, "gp");
        put(data, 204, 4909.0F); // trackLengthM

        const auto info = parseEvoStaticInfo(data);

        QVERIFY(info.has_value());
        QCOMPARE(text(info->smVersion), QStringLiteral("1.1"));
        QCOMPARE(text(info->acEvoVersion), QStringLiteral("0.9.1"));
        QCOMPARE(info->session, EvoSessionType::Race);
        QCOMPARE(text(info->sessionName), QStringLiteral("Race 1"));
        QCOMPARE(info->eventId, quint8{3});
        QCOMPARE(info->startingGrip, EvoStartingGrip::Optimum);
        QCOMPARE(info->startingAmbientTemperatureC, 21.5F);
        QCOMPARE(info->isOnline, quint8{1});
        QCOMPARE(info->numberOfSessions, 3);
        QCOMPARE(text(info->nation), QStringLiteral("Italy"));
        QCOMPARE(info->longitude, 11.25F);
        QCOMPARE(text(info->track), QStringLiteral("imola"));
        QCOMPARE(text(info->trackConfiguration), QStringLiteral("gp"));
        QCOMPARE(info->trackLengthM, 4909.0F);
    }

    void namesEvosNumbers()
    {
        QCOMPARE(gameName(Game::AssettoCorsaEvo), QStringLiteral("Assetto Corsa EVO"));
        QCOMPARE(evoFlagName(EvoFlagType::Yellow), QStringLiteral("Yellow"));
        QCOMPARE(evoSessionTypeName(EvoSessionType::Cruise), QStringLiteral("Cruise"));
        QCOMPARE(carLocationName(static_cast<EvoCarLocation>(9)), QStringLiteral("9"));
    }
};

QTEST_GUILESS_MAIN(EvoTest)

#include "evotest.moc"
