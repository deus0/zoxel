// tst: underwater, a camera in a source-water block is Underwater, its view tint eases in and back out
//  - the shared all-air chunk fixture, no player, generated world or terrain streaming
//  - run: bash bsh/tst.sh underwater --module terrains
byte zox_tst_uwater_stage = 0;
entity zox_tst_uwater_camera = 0;
int3 zox_tst_uwater_block = { 8, 8, 8 };
byte zox_tst_uwater_under = 0, zox_tst_uwater_out = 0;
float zox_tst_uwater_tint = -1, zox_tst_uwater_tint_out = -1;

static inline void zox_tst_uwater_fill(ecs* world, entity terrain, byte value) {
    WaterLevels levels;
    water_levels_get(world, zox_get_parent(world, terrain), &levels);
    const byte water = value ? levels.voxel[0][zox_water_level_source] : 0;
    for (int x = -2; x <= 2; x++) for (int y = -2; y <= 2; y++) for (int z = -2; z <= 2; z++) {
        water_flow_set(world, terrain, int3_add(zox_tst_uwater_block, (int3) { x, y, z }), water);
    }
}

byte zox_tst_underwater_ready(ecs* world) {
    const entity terrain = zox_tst_chunk3_parent_ready(world);
    if (!zox_valid(terrain)) {
        return 0;
    }
    local_terrain = terrain;
    if (zox_tst_uwater_stage == 0) {
        zox_tst_uwater_camera = zox_new();
        zox_setv(zox_tst_uwater_camera, Position3D,
            voxel_to_real_position(zox_tst_uwater_block, zox_getv(terrain, BlockScale), 0.5f));
        zox_setv(zox_tst_uwater_camera, ViewProjectionMatrix, float4x4_identity);
        zox_setv(zox_tst_uwater_camera, CameraTint, 0);
        zox_tst_uwater_fill(world, terrain, 1);
        zox_tst_progress(++zox_tst_uwater_stage * 1000);
        return 0;
    }
    const entity camera = zox_tst_uwater_camera;
    if (zox_tst_uwater_stage == 1) {
        zox_tst_waiting = "the camera to go under water";
        const float tint = zox_has(camera, CameraTint) ? zox_getv(camera, CameraTint) : -1;
        zox_tst_progress(1000 + (int) (tint * 100));
        if (!zox_has(camera, Underwater) || tint <= 0.9f) {
            return 0;
        }
        zox_tst_uwater_under = 1;
        zox_tst_uwater_tint = tint;
    } else if (zox_tst_uwater_stage == 2) {
        zox_tst_uwater_fill(world, terrain, 0);
    } else if (zox_tst_uwater_stage == 3) {
        zox_tst_waiting = "the camera to come out of the water";
        const float tint = zox_has(camera, CameraTint) ? zox_getv(camera, CameraTint) : -1;
        zox_tst_progress(3000 + (int) ((1 - tint) * 100));
        if (zox_has(camera, Underwater) || tint < 0 || tint >= 0.05f) {
            return 0;
        }
        zox_tst_uwater_out = 1;
        zox_tst_uwater_tint_out = tint;
    } else {
        return 1;
    }
    zox_tst_progress(++zox_tst_uwater_stage * 1000);
    return 0;
}

void zox_tst_underwater_check(ecs* world) {
    (void) world;
    local_terrain = 0;
    zox_log("[tst] [metric] underwater: under [%i] tint [%.2f], out [%i] tint [%.2f]",
        zox_tst_uwater_under, zox_tst_uwater_tint, zox_tst_uwater_out, zox_tst_uwater_tint_out);
    zox_tst_check(zox_tst_uwater_stage == 4, "the test didn't finish, stage [%i]", zox_tst_uwater_stage);
    zox_tst_check(zox_tst_uwater_under, "the camera in water isn't Underwater");
    zox_tst_check(zox_tst_uwater_tint > 0.9f, "under water the view's tint is [%.2f], not over 0.9", zox_tst_uwater_tint);
    zox_tst_check(zox_tst_uwater_out, "out of the water the camera is still Underwater");
    zox_tst_check(zox_tst_uwater_tint_out >= 0 && zox_tst_uwater_tint_out < 0.05f,
        "out of water the view's tint is [%.2f], not under 0.05", zox_tst_uwater_tint_out);
}
