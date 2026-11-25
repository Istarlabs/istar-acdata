// SPDX-FileCopyrightText: 2026 Pascal Klose
// SPDX-License-Identifier: LGPL-3.0-or-later

#include "acdata/cars.h"
#include "acdata/names.h"

#include <QSet>
#include <QTest>

using namespace AcData;

class NamesTest : public QObject // NOLINT(misc-use-internal-linkage): moc needs the class at file scope
{
    Q_OBJECT

private Q_SLOTS:
    void namesTheGamesNumbers()
    {
        QCOMPARE(statusName(Status::Live), QStringLiteral("Live"));
        QCOMPARE(sessionTypeName(SessionType::Unknown), QStringLiteral("Unknown"));
        QCOMPARE(flagName(FlagType::Orange), QStringLiteral("Orange"));
        QCOMPARE(trackGripName(TrackGripStatus::Flooded), QStringLiteral("Flooded"));
        QCOMPARE(rainIntensityName(RainIntensity::Thunderstorm), QStringLiteral("Thunderstorm"));
        QCOMPARE(gameName(Game::AssettoCorsaCompetizione), QStringLiteral("Assetto Corsa Competizione"));
    }

    void keepsANumberWithoutAName()
    {
        QCOMPARE(flagName(static_cast<FlagType>(42)), QStringLiteral("42"));
        QCOMPARE(penaltyName(static_cast<PenaltyType>(-3)), QStringLiteral("-3"));
    }

    void findsACarByItsKunosId()
    {
        const AccCar car = accCar(u"porsche_991ii_gt3_r").value_or(AccCar{});

        QCOMPARE(car.name, QStringLiteral("Porsche 991 II GT3 R 2019"));
        QCOMPARE(car.carModelId, 23);
        QCOMPARE(car.maxSteeringAngle, 400);
        QCOMPARE(car.maxRpm, 9250);

        QVERIFY(!accCar(u"no_such_car").has_value());
    }

    void theCarTableHasNoDuplicates()
    {
        QSet<QString> kunosIds;
        QSet<int> carModelIds;

        for (const AccCar& car : accCars())
        {
            kunosIds.insert(car.kunosId.toString());
            carModelIds.insert(car.carModelId);
            QVERIFY2(car.maxSteeringAngle > 0 && car.maxRpm > 0, qPrintable(car.kunosId.toString()));
        }

        QCOMPARE(kunosIds.size(), qsizetype{43});
        QCOMPARE(carModelIds.size(), qsizetype{43});
    }
};

QTEST_GUILESS_MAIN(NamesTest)

#include "namestest.moc"
