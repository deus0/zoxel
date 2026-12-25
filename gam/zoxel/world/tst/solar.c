// tst: zoxel_solar, a realm generating gets its sun in its solar step (sys/solar.c), its sunset from its seed;
//  generated again it has its one sun, not two
//  - run: bash bsh/tst.sh zoxel_solar
entity zox_tst_solar_realm = 0;
byte zox_tst_solar_generated = 0;
uint zox_tst_solar_suns = 0;
color_rgb zox_tst_solar_sunset;

byte zox_tst_zoxel_solar_ready(ecs* world) {
    zox_tst_waiting = "the realm generated twice";
    if (!zox_tst_solar_realm) {
        zox_tst_solar_realm = zox_ins(world, prefab_realm);
        zox_setv(zox_tst_solar_realm, Seed, 1234);
        realm_generate_start(world, zox_tst_solar_realm);
        return 0;
    }
    zox_tst_progress(zox_tst_solar_generated * 100 + zox_getv(zox_tst_solar_realm, GenerateCounter));
    if (realm_generating(world, zox_tst_solar_realm)) {
        return 0;
    }
    if (++zox_tst_solar_generated == 1) {
        realm_generate_start(world, zox_tst_solar_realm);
        return 0;
    }
    entity suns[4];
    zox_tst_solar_suns = zox_get_children_by_id(world, zox_tst_solar_realm, suns, 4, zox_id(Sun));
    if (zox_tst_solar_suns) {
        zox_tst_solar_sunset = zox_getv(suns[0], SecondaryColorRGB);
    }
    return 1;
}

void zox_tst_zoxel_solar_check(ecs* world) {
    (void) world;
    const color_rgb s = zox_tst_solar_sunset, seeded = zoxel_sunset_color(1234);
    zox_tst_check(zox_tst_solar_suns == 1, "the realm generated twice has [%u] suns, not its one", zox_tst_solar_suns);
    zox_tst_check(s.r == seeded.r && s.g == seeded.g && s.b == seeded.b, "its sun's sunset [%i %i %i] isn't its seed's [%i %i %i]",
        s.r, s.g, s.b, seeded.r, seeded.g, seeded.b);
}

