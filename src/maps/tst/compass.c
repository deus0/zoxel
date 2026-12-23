// tst: map_compass, the north "N" on a map (spawn_map_compass)
//  - bare: a body (Layer 2), the compass label spawned on it once per value of zox_maps_flip_z
//  - each label: the body's child, tagged MapCompass, its anchor on the side north is on: top (anchor y 1)
//      when flip_z is 1, bottom (y 0) when 0; zox_maps_flip_z restored after
static entity zox_tst_cp_body;
static entity zox_tst_cp_labels[2];
static byte zox_tst_cp_flip;

static byte zox_tst_map_compass_ready(ecs* world) {
    if (zox_tst_cp_body) {
        return 1;
    }
    zox_tst_cp_flip = zox_maps_flip_z;
    zox_tst_cp_body = zox_new();
    zox_setv(zox_tst_cp_body, Layer, 2);
    for (int i = 0; i < 2; i++) {
        zox_maps_flip_z = i;
        zox_tst_cp_labels[i] = spawn_map_compass(world, zox_tst_cp_body, 5);
    }
    zox_maps_flip_z = zox_tst_cp_flip;
    return 0;
}

static void zox_tst_map_compass_check(ecs* world) {
    for (int i = 0; i < 2; i++) {
        const entity label = zox_tst_cp_labels[i];
        zox_tst_check(zox_get_parent(world, label) == zox_tst_cp_body, "compass label [%i] is not the body's child", i);
        zox_tst_check(zox_has(label, MapCompass), "compass label [%i] has no MapCompass", i);
        const float2 anchor = zox_getv(label, Anchor);
        zox_tst_check(anchor.y == i, "compass label [%i] anchor y [%f], flip_z [%i] puts north at the %s", i, anchor.y, i,
            i ? "top" : "bottom");
    }
    zox_tst_check(zox_maps_flip_z == zox_tst_cp_flip, "zox_maps_flip_z left [%i], was [%i]", zox_maps_flip_z, zox_tst_cp_flip);
}

void zox_tsts_map_compass(ecs* world) {
    zox_tst_add("map_compass", zox_tst_map_compass_ready, zox_tst_map_compass_check, 10);
    zox_tst_set_setup("map_compass", NULL, 1);
}
