// tst: home_roofs, roof shapes (build_home, towns/fun/home.c): flat is flat, peaked rises a block a column in from its
//  long sides to a ridge, symmetric, gables at its ends, a turned home's ridge turns with it
//  - run: bash bsh/tst.sh home_roofs
byte zox_tst_home_roofs_ready(ecs* world) {
    (void) world;
    return 1;
}

// the highest box of a block over a column, -1 if none
static inline int zox_tst_build_top(const Building* b, int2 g, byte block) {
    int top = -1;
    for (byte i = 0; i < b->count; i++) {
        const BuildBox* box = &b->boxes[i];
        if (box->block == block && g.x >= box->min.x && g.x <= box->max.x && g.y >= box->min.z && g.y <= box->max.z) {
            top = int_max(top, box->max.y);
        }
    }
    return top;
}

static inline int zox_tst_build_at(const Building* b, int3 g) {
    int block = -1;
    for (byte i = 0; i < b->count; i++) {
        const BuildBox* box = &b->boxes[i];
        if (g.x >= box->min.x && g.x <= box->max.x && g.y >= box->min.y && g.y <= box->max.y &&
            g.z >= box->min.z && g.z <= box->max.z) {
            block = box->block;
        }
    }
    return block;
}

void zox_tst_home_roofs_check(ecs* world) {
    (void) world;
    const HomeBlocks blocks = { .wall = 1, .floor = 2, .roof = 3, .glow = 0 };
    const TownHome flat = { { 100, 100 }, { 5, 3 }, 0, 10, 0, 6 };
    const TownHome peaked = { { 100, 100 }, { 5, 3 }, 1, 10, 0, 6 };   // longer along x: its ridge runs along x
    const TownHome turned = { { 100, 100 }, { 3, 5 }, 1, 10, 1, 6 };   // facing +x, longer along z: its ridge along z
    Building b;
    int3 glow;
    const int roof = 10 + 6;
    build_home(&b, &flat, &blocks, &glow);
    int flat_rises = 0;
    for (int x = 95; x <= 105; x++) for (int y = 97; y <= 103; y++) {
        flat_rises += zox_tst_build_top(&b, (int2) { x, y }, 3) != roof;
    }
    zox_tst_check(!flat_rises, "a flat roof isn't flat at [%i] columns", flat_rises);
    build_home(&b, &peaked, &blocks, &glow);
    #define zox_tst_rise(g) (zox_tst_build_top(&b, g, 3) - roof)
    zox_tst_check(zox_tst_rise(((int2) { 100, 97 })) == 0, "a peaked roof doesn't start at its wall");
    zox_tst_check(zox_tst_rise(((int2) { 100, 100 })) == 3, "its ridge isn't 3 up, it's [%i]", zox_tst_rise(((int2) { 100, 100 })));
    int asymmetric = 0, steps = 0;
    for (int y = 97; y <= 100; y++) {
        asymmetric += zox_tst_rise(((int2) { 102, y })) != zox_tst_rise(((int2) { 102, 200 - y }));
        steps += y > 97 && zox_tst_rise(((int2) { 102, y })) != zox_tst_rise(((int2) { 102, y - 1 })) + 1;
    }
    zox_tst_check(!asymmetric && !steps, "the roof isn't a symmetric slope, [%i] uneven, [%i] steps off", asymmetric, steps);
    // gables: its ends walled up to the roof, a side isn't
    zox_tst_check(zox_tst_build_top(&b, (int2) { 95, 100 }, 1) == roof + 2 && zox_tst_build_top(&b, (int2) { 105, 100 }, 1) == roof + 2,
        "its ends aren't gables, walled to [%i]", zox_tst_build_top(&b, (int2) { 95, 100 }, 1));
    zox_tst_check(zox_tst_build_top(&b, (int2) { 100, 97 }, 1) == roof - 1, "a side is walled over its wall height");
    zox_tst_check(int3_equals(glow, (int3) { 100, roof + 3, 100 }), "its glow stone isn't at its ridge's middle");
    // turned: the same roof, its ridge along z
    build_home(&b, &turned, &blocks, &glow);
    zox_tst_check(zox_tst_rise(((int2) { 97, 100 })) == 0 && zox_tst_rise(((int2) { 100, 100 })) == 3 && zox_tst_rise(((int2) { 100, 103 })) == 3,
        "a turned home's ridge doesn't run along z");
    const int2 room = home_half_local(&turned);
    const int2 inside[] = { { 0, 0 }, { -room.x + 1, 0 }, { room.x - 1, 0 }, { 0, -room.y + 1 } };
    for (byte i = 0; i < sizeof(inside) / sizeof(inside[0]); i++) {
        const int2 offset = build_turn(turned.facing, inside[i].x, inside[i].y);
        const int3 at = { turned.center.x + offset.x, turned.floor + 2, turned.center.y + offset.y };
        zox_tst_check(zox_tst_build_at(&b, at) == 0, "a turned home leaves preexisting water in its room at [%i %i %i]",
            at.x, at.y, at.z);
    }
    #undef zox_tst_rise
}


// tst: glow_light, a glow stone lights a dark tunnel, fading with distance, and removing it darkens it again
//  - a fixed-seed chunk3 parent, no player or streaming: a solid 10 x 3 x 3 box in its middle chunk, the eight air
//    voxels inside it the sealed tunnel (local x 4 to 11); a glow stone at x 4
//  - every step waits for the fixture's edits, lighting and meshes to settle, not a time; the tunnel is dark before
//    the stone, lit and falling off with distance beside it, and dark again after its removal
//  - run: bash bsh/tst.sh glow_light
byte zox_tst_glow_stage = 0;
byte zox_tst_glow_before[8];
byte zox_tst_glow_lit[8];
byte zox_tst_glow_dark[8];

static inline void zox_tst_glow_set(ecs* world, entity chunk, byte3 position, byte value) {
    VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
    a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = value, .position = position });
}

static inline void zox_tst_glow_read(ecs* world, entity chunk, byte* lights) {
    const byte depth = zox_getv(chunk, NodeDepth);
    for (byte i = 0; i < 8; i++) {
        lights[i] = chunk_light_brightest(world, chunk, depth, (byte3) { 4 + i, 8, 8 });
    }
}

byte zox_tst_glow_light_ready(ecs* world) {
    if (!zox_tst_chunk3_parent_ready(world)) {
        return 0;
    }
    zox_tst_progress(zox_tst_glow_stage);
    const entity chunk = zox_tst_chunk_at(world, (int3) { 0, 0, 0 });
    if (zox_tst_glow_stage == 0) {
        zox_tst_waiting = "a sealed tunnel in the middle chunk";
        const byte solid = zox_tst_chunks_block(world, zox_block_material_solid, 0);
        VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
        for (byte x = 3; x <= 12; x++) for (byte y = 7; y <= 9; y++) for (byte z = 7; z <= 9; z++) {
            if (x == 3 || x == 12 || y == 7 || y == 9 || z == 7 || z == 9) {
                a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = solid, .position = (byte3) { x, y, z } });
            }
        }
        zox_tst_glow_stage = 1;
        return 0;
    }
    if (zox_tst_glow_stage == 1) {
        zox_tst_glow_read(world, chunk, zox_tst_glow_before);
        const entity glow = zox_get_child_by_id(world, zox_tst_chunks_realm, zox_id(BlockGlowStone));
        zox_tst_glow_set(world, chunk, (byte3) { 4, 8, 8 }, zox_getv(glow, BlockIndex));
        zox_tst_glow_stage = 2;
        return 0;
    }
    if (zox_tst_glow_stage == 2) {
        zox_tst_glow_read(world, chunk, zox_tst_glow_lit);
        zox_tst_glow_set(world, chunk, (byte3) { 4, 8, 8 }, 0);
        zox_tst_glow_stage = 3;
        return 0;
    }
    zox_tst_glow_read(world, chunk, zox_tst_glow_dark);
    zox_tst_glow_stage = 4;
    return 1;
}

void zox_tst_glow_light_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_glow_stage == 4, "the light test stopped at stage [%i]", zox_tst_glow_stage);
    if (zox_tst_glow_stage != 4) {
        return;
    }
    int initially_lit = 0;
    for (int i = 0; i < 8; i++) {
        initially_lit += zox_tst_glow_before[i] > darklight + 4;
    }
    zox_tst_check(!initially_lit, "[%i] sealed tunnel voxels were lit before the glow stone", initially_lit);
    zox_log("[tst] lit [%i %i %i %i %i %i %i] dark [%i %i %i %i %i %i %i]",
        zox_tst_glow_lit[1], zox_tst_glow_lit[2], zox_tst_glow_lit[3], zox_tst_glow_lit[4], zox_tst_glow_lit[5], zox_tst_glow_lit[6], zox_tst_glow_lit[7],
        zox_tst_glow_dark[1], zox_tst_glow_dark[2], zox_tst_glow_dark[3], zox_tst_glow_dark[4], zox_tst_glow_dark[5], zox_tst_glow_dark[6], zox_tst_glow_dark[7]);
    // 0 was the glow stone, 1 beside it
    zox_tst_check(zox_tst_glow_lit[1] > darklight + 100, "beside the glow stone is [%i]", zox_tst_glow_lit[1]);
    int rising = 0;
    for (int i = 2; i < 8; i++) {
        rising += zox_tst_glow_lit[i] > zox_tst_glow_lit[i - 1];
    }
    zox_tst_check(!rising, "the light doesn't fade along the tunnel ([%i] rises)", rising);
    int lit_after = 0;
    for (int i = 0; i < 8; i++) {
        lit_after += zox_tst_glow_dark[i] > darklight + 4;
    }
    zox_tst_check(!lit_after, "[%i] tunnel voxels still lit after the glow stone was removed", lit_after);
}

// a realm's block with a tag, its voxel value, 0 if none
static inline int zox_tst_block_id(ecs* world, entity realm, entity tag) {
    const entity block = zox_get_child_by_id(world, realm, tag);
    return zox_valid(block) ? zox_getv(block, BlockIndex) : 0;
}

static inline const char* zox_tst_block_name(ecs* world, entity realm, byte id) {
    const BlockLinks* blocks = zox_get(realm, BlockLinks);
    for (int i = 0; blocks && i < blocks->length; i++) {
        if (zox_getv(blocks->value[i], BlockIndex) == id) {
            return zox_getn(blocks->value[i]);
        }
    }
    return "unknown";
}

void zox_tsts_town_maps(ecs* world) {
    zox_tst_add("home_roofs", zox_tst_home_roofs_ready, zox_tst_home_roofs_check, 120);
    zox_tst_set_setup("home_roofs", NULL, 1);
    zox_tst_add("glow_light", zox_tst_glow_light_ready, zox_tst_glow_light_check, 120);
    zox_tst_set_setup("glow_light", NULL, 1);
}
