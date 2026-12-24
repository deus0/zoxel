// tst: climate_units, a climate 0 to 1 reads as degrees and percent and back (fun/climate.c)
//  - real of 0 on an axis is the coldest, of 1 the hottest, of a half their middle
//  - percent is c.y * 100: 0 gives 0, 1 gives 100, a half gives 50
//  - unit of what real gives is the climate again, within 0.0001
//  - run: bash bsh/tst.sh climate_units
static void zox_tst_climate_units_check(ecs* world) {
    (void) world;
    // degrees between the coldest and the hottest, percent of 100
    const float2 zero = climate_real((float2) { 0, 0 });
    const float2 one = climate_real((float2) { 1, 1 });
    const float2 half = climate_real((float2) { 0.5f, 0.5f });
    zox_tst_check(fabsf(zero.x - climate_coldest) < 0.0001f, "real of 0 gave [%f] degrees, expected [%f]",
        zero.x, (float) climate_coldest);
    zox_tst_check(fabsf(one.x - climate_hottest) < 0.0001f, "real of 1 gave [%f] degrees, expected [%f]",
        one.x, (float) climate_hottest);
    zox_tst_check(fabsf(half.x - (climate_coldest + climate_hottest) / 2) < 0.0001f, "real of a half gave [%f] degrees, not the middle", half.x);
    zox_tst_check(fabsf(zero.y) < 0.0001f, "real of 0 gave [%f] percent, expected 0", zero.y);
    zox_tst_check(fabsf(one.y - 100) < 0.0001f, "real of 1 gave [%f] percent, expected 100", one.y);
    zox_tst_check(fabsf(half.y - 50) < 0.0001f, "real of a half gave [%f] percent, expected 50", half.y);
    // unit of what real gives is the climate again
    const float2 mid = { 0.3f, 0.7f };
    const float2 back = climate_unit(climate_real(mid));
    zox_tst_check(fabsf(back.x - mid.x) < 0.0001f, "unit of real 0.3 gave [%f], expected 0.3", back.x);
    zox_tst_check(fabsf(back.y - mid.y) < 0.0001f, "unit of real 0.7 gave [%f], expected 0.7", back.y);
    const float2 back_zero = climate_unit(zero);
    const float2 back_one = climate_unit(one);
    zox_tst_check(fabsf(back_zero.x) < 0.0001f && fabsf(back_zero.y) < 0.0001f,
        "unit of real 0 gave [%f] [%f], expected 0 0", back_zero.x, back_zero.y);
    zox_tst_check(fabsf(back_one.x - 1) < 0.0001f && fabsf(back_one.y - 1) < 0.0001f,
        "unit of real 1 gave [%f] [%f], expected 1 1", back_one.x, back_one.y);
}
