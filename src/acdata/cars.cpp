// SPDX-FileCopyrightText: 2026 Pascal Klose
// SPDX-License-Identifier: LGPL-3.0-or-later

#include "acdata/cars.h"

#include <array>

namespace AcData
{
    namespace
    {
        // Appendices 2 (Kunos id), 5 (max steering angle), 6 (CarModelId) and 7 (max RPM) of the documentation. The
        // names are spelled as the makers spell them, which fixes the document's typos ("Porsche9 91", "GT42 018",
        // "911 II GT3 R"); the ids and numbers are as printed.
        // NOLINTBEGIN(modernize-use-designated-initializers): a table, one row per car, its columns named in AccCar
        constexpr std::array Cars{
            // GT3 - 2018
            AccCar{u"amr_v12_vantage_gt3", u"Aston Martin Vantage V12 GT3 2013", 12, 320, 7750},
            AccCar{u"audi_r8_lms", u"Audi R8 LMS 2015", 3, 360, 8650},
            AccCar{u"bentley_continental_gt3_2016", u"Bentley Continental GT3 2015", 11, 320, 7500},
            AccCar{u"bentley_continental_gt3_2018", u"Bentley Continental GT3 2018", 8, 320, 7400},
            AccCar{u"bmw_m6_gt3", u"BMW M6 GT3 2017", 7, 283, 7100},
            AccCar{u"jaguar_g3", u"Emil Frey Jaguar G3 2012", 14, 360, 8750},
            AccCar{u"ferrari_488_gt3", u"Ferrari 488 GT3 2018", 2, 240, 7300},
            AccCar{u"honda_nsx_gt3", u"Honda NSX GT3 2017", 17, 310, 7500},
            AccCar{u"lamborghini_gallardo_rex", u"Lamborghini Gallardo G3 Reiter 2017", 13, 360, 8650},
            AccCar{u"lamborghini_huracan_gt3", u"Lamborghini Huracan GT3 2015", 4, 310, 8650},
            AccCar{u"lamborghini_huracan_st", u"Lamborghini Huracan ST 2015", 18, 310, 8650},
            AccCar{u"lexus_rc_f_gt3", u"Lexus RC F GT3 2016", 15, 320, 7750},
            AccCar{u"mclaren_650s_gt3", u"McLaren 650S GT3 2015", 5, 240, 7500},
            AccCar{u"mercedes_amg_gt3", u"Mercedes-AMG GT3 2015", 1, 320, 7900},
            AccCar{u"nissan_gt_r_gt3_2017", u"Nissan GT-R Nismo GT3 2015", 10, 320, 7500},
            AccCar{u"nissan_gt_r_gt3_2018", u"Nissan GT-R Nismo GT3 2018", 6, 320, 7500},
            AccCar{u"porsche_991_gt3_r", u"Porsche 991 GT3 R 2018", 0, 400, 9250},
            AccCar{u"porsche_991ii_gt3_cup", u"Porsche 991 II GT3 Cup 2017", 9, 400, 8500},
            // GT3 - 2019
            AccCar{u"amr_v8_vantage_gt3", u"Aston Martin V8 Vantage GT3 2019", 20, 320, 7250},
            AccCar{u"audi_r8_lms_evo", u"Audi R8 LMS Evo 2019", 19, 360, 8650},
            AccCar{u"honda_nsx_gt3_evo", u"Honda NSX GT3 Evo 2019", 21, 310, 7650},
            AccCar{u"lamborghini_huracan_gt3_evo", u"Lamborghini Huracan GT3 Evo 2019", 16, 310, 8650},
            AccCar{u"mclaren_720s_gt3", u"McLaren 720S GT3 2019", 22, 240, 7700},
            AccCar{u"porsche_991ii_gt3_r", u"Porsche 991 II GT3 R 2019", 23, 400, 9250},
            // GT4
            AccCar{u"alpine_a110_gt4", u"Alpine A110 GT4 2018", 50, 360, 6450},
            AccCar{u"amr_v8_vantage_gt4", u"Aston Martin Vantage AMR GT4 2018", 51, 320, 7000},
            AccCar{u"audi_r8_gt4", u"Audi R8 LMS GT4 2016", 52, 360, 8650},
            AccCar{u"bmw_m4_gt4", u"BMW M4 GT4 2018", 53, 246, 7600},
            AccCar{u"chevrolet_camaro_gt4r", u"Chevrolet Camaro GT4.R 2017", 55, 360, 7500},
            AccCar{u"ginetta_g55_gt4", u"Ginetta G55 GT4 2012", 56, 360, 7200},
            AccCar{u"ktm_xbow_gt4", u"KTM X-Bow GT4 2016", 57, 290, 6500},
            AccCar{u"maserati_mc_gt4", u"Maserati GranTurismo MC GT4 2016", 58, 450, 7000},
            AccCar{u"mclaren_570s_gt4", u"McLaren 570S GT4 2016", 59, 240, 7600},
            AccCar{u"mercedes_amg_gt4", u"Mercedes-AMG GT4 2016", 60, 246, 7000},
            AccCar{u"porsche_718_cayman_gt4_mr", u"Porsche 718 Cayman GT4 MR 2019", 61, 400, 7800},
            // GT3 - 2020
            AccCar{u"ferrari_488_gt3_evo", u"Ferrari 488 GT3 Evo 2020", 24, 240, 7600},
            AccCar{u"mercedes_amg_gt3_evo", u"Mercedes-AMG GT3 Evo 2020", 25, 320, 7600},
            // GT3 - 2021
            AccCar{u"bmw_m4_gt3", u"BMW M4 GT3 2021", 30, 270, 7000},
            // Challengers Pack - 2022
            AccCar{u"audi_r8_lms_evo_ii", u"Audi R8 LMS Evo II 2022", 31, 360, 8650},
            AccCar{u"bmw_m2_cs_racing", u"BMW M2 Cup 2020", 27, 180, 7520},
            AccCar{u"ferrari_488_challenge_evo", u"Ferrari 488 Challenge Evo 2020", 26, 240, 8000},
            AccCar{u"lamborghini_huracan_st_evo2", u"Lamborghini Huracan ST Evo2 2021", 29, 310, 8650},
            AccCar{u"porsche_992_gt3_cup", u"Porsche 992 GT3 Cup 2021", 28, 270, 8750},
        };
        // NOLINTEND(modernize-use-designated-initializers)
    } // namespace

    std::span<const AccCar> accCars()
    {
        return Cars;
    }

    std::optional<AccCar> accCar(QStringView kunosId)
    {
        for (const AccCar& car : Cars)
        {
            if (car.kunosId == kunosId)
            {
                return car;
            }
        }

        return std::nullopt;
    }
} // namespace AcData
