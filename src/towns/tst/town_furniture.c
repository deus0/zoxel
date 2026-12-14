// tst: lamp_light, a street lamp placed lights from its head (its top filler), removed it goes dark (lights3/sys/editing.c)
//  - two sealed shafts built by hand in the chunk3 parent fixture, a lamp at each one's bottom: one in a chunk, one
//    whose head is in the chunk over it (its base at the chunk's top but one)
//  - lit: the air over each head a step from its light (lit from its base, it was three steps down there);
//    removed: dark again
//  - run: bash bsh/tst.sh lamp_light
static inline int zox_tst_terrain_busy(ecs* world, entity terrain);
#define zox_tst_ll_lamps 2
byte zox_tst_ll_stage = 0;
entity zox_tst_ll_terrain = 0;
int3 zox_tst_ll_bases[zox_tst_ll_lamps];
int zox_tst_ll_lit[zox_tst_ll_lamps], zox_tst_ll_dark[zox_tst_ll_lamps];
int zox_tst_ll_emits = 0;
double zox_tst_ll_removed_at = 0;
byte zox_tst_ll_logged = 0;

// a world block's light, -1 if its chunk isn't loaded
static inline int zox_tst_ll_light(ecs* world, entity terrain, int3 block) {
    const byte depth = zox_getv(terrain, NodeDepth);
    const int length = octree_size(depth);
    const int3 c = block_position_to_chunk_position(block, depth);
    const entity chunk = int3_hashmap_get(zox_get(terrain, ChunkLinks)->value, c);
    if (!zox_valid(chunk) || !zox_has(chunk, LightOctree)) {
        return -1;
    }
    return chunk_light_brightest(world, chunk, depth, (byte3) { block.x - c.x * length, block.y - c.y * length, block.z - c.z * length });
}

static inline byte zox_tst_ll_set(ecs* world, entity terrain, int3 block, byte value, byte data) {
    const byte depth = zox_getv(terrain, NodeDepth);
    const int length = octree_size(depth);
    const int3 c = block_position_to_chunk_position(block, depth);
    const entity chunk = int3_hashmap_get(zox_get(terrain, ChunkLinks)->value, c);
    if (!zox_valid(chunk) || !zox_has(chunk, VoxelNodeQueue)) {
        return 0;
    }
    a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = value, .data = data,
        .position = (byte3) { block.x - c.x * length, block.y - c.y * length, block.z - c.z * length } });
    return 1;
}

// a lamp and its fillers at base (lamp 0 removes them)
static inline void zox_tst_ll_place(ecs* world, entity terrain, int3 base, byte lamp, byte filler) {
    for (int h = 0; h < 3; h++) {
        zox_tst_ll_set(world, terrain, (int3) { base.x, base.y + h, base.z }, lamp ? (h ? filler : lamp) : 0,
            lamp ? (h ? block_offset_encode((int3) { 0, -h, 0 }) : 1) : 0);
    }
}

byte zox_tst_lamp_light_ready(ecs* world) {
    const entity terrain = zox_tst_chunks_parent;
    const entity realm = zox_tst_chunks_realm;
    if (!zox_valid(realm)) {
        zox_tst_chunk3_parent_ready(world);
        return 0;
    }
    const byte lamp = zox_tst_block_id(world, realm, zox_id(BlockLamp));
    const byte filler = zox_tst_block_id(world, realm, zox_id(BlockFiller));
    zox_tst_progress(zox_tst_ll_stage * 1000 + zox_tst_ll_lit[0] + zox_tst_ll_lit[1] + zox_tst_ll_dark[0] + zox_tst_ll_dark[1]);
    if (zox_tst_ll_stage == 0) {
        zox_tst_waiting = "two hand-built sealed shafts";
        if (!zox_tst_chunk3_parent_ready(world)) {
            return 0;
        }
        const byte solid = zox_tst_chunks_block(world, zox_block_material_solid, 0);
        zox_tst_check(lamp && filler && solid, "the realm has no lamp [%i], filler [%i] or solid [%i]", lamp, filler, solid);
        if (!lamp || !filler || !solid) {
            return 1;
        }
        zox_tst_ll_bases[0] = (int3) { 4, 4, 8 };
        zox_tst_ll_bases[1] = (int3) { 11, 14, 8 };
        for (int l = 0; l < zox_tst_ll_lamps; l++) {
            const int3 b = zox_tst_ll_bases[l];
            for (int x = -1; x <= 1; x++) for (int y = -1; y <= 4; y++) for (int z = -1; z <= 1; z++) {
                const byte shaft = x == 0 && z == 0 && y >= 0 && y <= 3;
                zox_tst_ll_set(world, terrain, (int3) { b.x + x, b.y + y, b.z + z }, shaft ? 0 : solid, 0);
            }
        }
        zox_tst_ll_terrain = terrain;
        zox_tst_ll_emits = zox_getv(zox_get_child_by_id(world, realm, zox_id(BlockLamp)), BlockLight);
        zox_tst_ll_stage = 1;
        return 0;
    }
    if (zox_tst_ll_stage == 1) {
        zox_tst_waiting = "the shafts to settle dark";
        if (!zox_tst_chunk3_parent_ready(world)) {
            return 0;
        }
        // an explicit baseline: generation and the sealed edits can leave unrelated sky light in this shared fixture
        iter chunks = zox_children(world, terrain);
        while (zox_children_next(chunks)) {
            for (int i = 0; i < chunks.count; i++) {
                chunk_lights_clear(world, chunks.entities[i]);
            }
        }
        for (int l = 0; l < zox_tst_ll_lamps; l++) {
            zox_tst_ll_place(world, terrain, zox_tst_ll_bases[l], lamp, filler);
        }
        zox_tst_ll_stage = 2;
        return 0;
    }
    if (zox_tst_ll_stage == 2) {
        zox_tst_waiting = "the lamps to light";
        const int head = zox_tst_ll_emits - light_air_decay;
        byte lit = 1;
        for (int l = 0; l < zox_tst_ll_lamps; l++) {
            const int3 b = zox_tst_ll_bases[l];
            zox_tst_ll_lit[l] = zox_tst_ll_light(world, terrain, (int3) { b.x, b.y + 3, b.z });
            lit &= zox_tst_ll_lit[l] >= head;
        }
        if (!lit) {
            return 0;
        }
        for (int l = 0; l < zox_tst_ll_lamps; l++) {
            zox_tst_ll_place(world, terrain, zox_tst_ll_bases[l], 0, 0);
        }
        zox_tst_ll_removed_at = zox_current_time;
        zox_tst_ll_stage = 3;
        return 0;
    }
    zox_tst_waiting = "the lamps' light to go";
    if (!zox_tst_ll_logged && zox_tst_ll_removed_at && zox_current_time - zox_tst_ll_removed_at > 10) {
        zox_tst_ll_logged = 1;
        const byte depth = zox_getv(terrain, NodeDepth);
        for (int l = 0; l < zox_tst_ll_lamps; l++) {
            const int3 base = zox_tst_ll_bases[l];
            const int3 head = { base.x, base.y + 2, base.z };
            const entity base_chunk = int3_hashmap_get(zox_get(terrain, ChunkLinks)->value, block_position_to_chunk_position(base, depth));
            const entity head_chunk = int3_hashmap_get(zox_get(terrain, ChunkLinks)->value, block_position_to_chunk_position(head, depth));
            const DarkQueue* dark_queue = zox_valid(head_chunk) ? zox_get(head_chunk, DarkQueue) : NULL;
            const LightQueue* light_queue = zox_valid(head_chunk) ? zox_get(head_chunk, LightQueue) : NULL;
            const byte3 local = get_positionl_byte3((int3) { base.x, base.y + 3, base.z }, byte3_single(octree_size(depth)));
            const LightOctree* sky = chunk_lights(world, head_chunk, zox_light_sky);
            const LightOctree* block = chunk_lights(world, head_chunk, zox_light_block);
            const byte sky_light = sky ? getv_LightOctree(sky, depth, local) : 0;
            const byte block_light = block ? getv_LightOctree(block, depth, local) : 0;
            const entity linked = zox_valid(base_chunk) ? zox_getv(base_chunk, ChunkNeighbors)[direction_up] : 0;
            zox_log("[tst] lamp [%i] head chunk [%lu], linked up [%lu], dark queue [%i], light queue [%i], sky/block [%i/%i]",
                l, head_chunk, linked, dark_queue ? dark_queue->count : -1, light_queue ? light_queue->count : -1,
                sky_light, block_light);
        }
    }
    byte dark = 1;
    for (int l = 0; l < zox_tst_ll_lamps; l++) {
        const int3 b = zox_tst_ll_bases[l];
        zox_tst_ll_dark[l] = zox_tst_ll_light(world, terrain, (int3) { b.x, b.y + 3, b.z });
        dark &= zox_tst_ll_dark[l] <= darklight + 4;
    }
    if (!dark) {
        return 0;
    }
    zox_tst_ll_stage = 4;
    return 1;
}

void zox_tst_lamp_light_check(ecs* world) {
    (void) world;
    const int head = zox_tst_ll_emits - light_air_decay;
    zox_log("[tst] [metric] lamp_light over the heads: lit [%i %i] (from the head [%i]) dark [%i %i]",
        zox_tst_ll_lit[0], zox_tst_ll_lit[1], head, zox_tst_ll_dark[0], zox_tst_ll_dark[1]);
    zox_tst_check(zox_tst_ll_lit[0] >= head, "over the lamp's head is [%i], not [%i]: not lit from its head", zox_tst_ll_lit[0], head);
    zox_tst_check(zox_tst_ll_lit[1] >= head, "over the lamp's head in the chunk over its base is [%i], not [%i]", zox_tst_ll_lit[1], head);
    zox_tst_check(zox_tst_ll_dark[0] <= darklight + 4 && zox_tst_ll_dark[1] <= darklight + 4,
        "removed, over the lamps' heads is still lit [%i %i]", zox_tst_ll_dark[0], zox_tst_ll_dark[1]);
}


// tst: window_light, a glow stone's light passes a window (BlockWindow, its BlockLightPass) into a sealed room, not a
//  wall in its place
//  - two sealed rows built by hand in the chunk3 parent fixture: a glow stone, then a window (or a solid block), then
//    a room's air block
//  - lit: the room behind the window lit two steps from the glow stone, the one behind the wall dark
//  - daytime: two sealed rooms under the sky (3 blocks a side inside), one with a window in a wall: its floor beside
//    the window lit by the sky through it (3 sky light steps, light_sky_decay each), the windowless one's dark; and a cave,
//    a tunnel open to the sky at one end: 16 blocks in, dark (the sky's light spreads no further)
//  - run: bash bsh/tst.sh window_light
byte zox_tst_wl_stage = 0;
int3 zox_tst_wl_bases[2] = { { 3, 4, 4 }, { 3, 4, 11 } };
int zox_tst_wl_lit[2] = { 0, 0 };
int zox_tst_wl_emits = 0;
int3 zox_tst_wl_rooms[2] = { { 10, 4, 3 }, { 10, 4, 10 } };    // a room's shell's corner, its inside 1 to 3 from it
int zox_tst_wl_floors[2] = { 0, 0 };
int zox_tst_wl_frames = 0;
int zox_tst_wl_cave[2] = { 0, 0 };     // the cave's light 4 and 16 blocks in

// a cave: a tunnel along x from x -15 (open) to 8, 1 wide and 2 high (y 4, 5) at z -8, its shell solid
static inline void zox_tst_wl_tunnel(ecs* world, entity terrain, byte solid) {
    for (int x = -15; x <= 8; x++) for (int y = 3; y <= 6; y++) for (int z = -9; z <= -7; z++) {
        const byte air = (y == 4 || y == 5) && z == -8 && x < 8;
        zox_tst_ll_set(world, terrain, (int3) { x, y, z }, air ? 0 : solid, 0);
    }
}

// a sealed room's shell under the sky, a window at eye height in its -x wall's middle (or not)
static inline void zox_tst_wl_room(ecs* world, entity terrain, int3 c, byte solid, byte window) {
    for (int x = 0; x <= 4; x++) for (int y = 0; y <= 4; y++) for (int z = 0; z <= 4; z++) {
        const byte shell = !x || !y || !z || x == 4 || y == 4 || z == 4;
        const byte pane = window && !x && y == 2 && z == 2;
        zox_tst_ll_set(world, terrain, (int3) { c.x + x, c.y + y, c.z + z }, pane ? window : shell ? solid : 0, 0);
    }
}

// a room's floor (its lowest air) beside its window
static inline int zox_tst_wl_floor(ecs* world, entity terrain, int3 c) {
    return zox_tst_ll_light(world, terrain, (int3) { c.x + 1, c.y + 1, c.z + 2 });
}

byte zox_tst_window_light_ready(ecs* world) {
    const entity terrain = zox_tst_chunks_parent;
    const entity realm = zox_tst_chunks_realm;
    if (!zox_tst_chunk3_parent_ready(world) || !zox_valid(realm)) {
        zox_tst_waiting = "the chunk fixture";
        return 0;
    }
    const byte solid = zox_tst_chunks_block(world, zox_block_material_solid, 0);
    const byte glow = zox_tst_chunks_block(world, zox_block_material_solid, 230);
    const byte window = zox_tst_block_id(world, realm, zox_id(BlockWindow));
    zox_tst_progress(zox_tst_wl_stage * 1000 + zox_tst_wl_lit[0]);
    if (zox_tst_wl_stage == 0) {
        zox_tst_check(solid && glow && window, "the realm has no solid [%i], glow stone [%i] or window [%i]", solid, glow, window);
        if (!solid || !glow || !window) {
            return 1;
        }
        for (int l = 0; l < 2; l++) {
            const int3 b = zox_tst_wl_bases[l];
            for (int x = -1; x <= 3; x++) for (int y = -1; y <= 1; y++) for (int z = -1; z <= 1; z++) {
                const byte row = y == 0 && z == 0 && x >= 0 && x <= 2;
                zox_tst_ll_set(world, terrain, (int3) { b.x + x, b.y + y, b.z + z }, row ? 0 : solid, 0);
            }
        }
        for (int r = 0; r < 2; r++) {
            zox_tst_wl_room(world, terrain, zox_tst_wl_rooms[r], solid, r ? 0 : window);
        }
        zox_tst_wl_tunnel(world, terrain, solid);
        zox_tst_wl_stage = 3;
        return 0;
    }
    if (zox_tst_wl_stage == 3) {
        zox_tst_waiting = "the sky's light in the rooms to settle";
        zox_tst_wl_frames = zox_tst_chunks_busy(world, terrain) ? 0 : zox_tst_wl_frames + 1;
        if (zox_tst_wl_frames < 30) {
            return 0;
        }
        for (int r = 0; r < 2; r++) {
            zox_tst_wl_floors[r] = zox_tst_wl_floor(world, terrain, zox_tst_wl_rooms[r]);
        }
        for (int c = 0; c < 2; c++) {
            zox_tst_wl_cave[c] = zox_tst_ll_light(world, terrain, (int3) { -15 + (c ? 16 : 4), 4, -8 });
        }
        zox_tst_wl_stage = 1;
        return 0;
    }
    if (zox_tst_wl_stage == 1) {
        iter chunks = zox_children(world, terrain);
        while (zox_children_next(chunks)) {
            for (int i = 0; i < chunks.count; i++) {
                chunk_lights_clear(world, chunks.entities[i]);
            }
        }
        for (int l = 0; l < 2; l++) {
            const int3 b = zox_tst_wl_bases[l];
            zox_tst_ll_set(world, terrain, b, glow, 0);
            zox_tst_ll_set(world, terrain, (int3) { b.x + 1, b.y, b.z }, l ? solid : window, 0);
        }
        zox_tst_wl_emits = zox_getv(zox_get_child_by_id(world, realm, zox_id(BlockGlowStone)), BlockLight);
        zox_tst_wl_stage = 2;
        return 0;
    }
    zox_tst_waiting = "the room behind the window to light";
    for (int l = 0; l < 2; l++) {
        const int3 b = zox_tst_wl_bases[l];
        zox_tst_wl_lit[l] = zox_tst_ll_light(world, terrain, (int3) { b.x + 2, b.y, b.z });
    }
    return zox_tst_wl_lit[0] >= zox_tst_wl_emits - 2 * light_air_decay;
}

void zox_tst_window_light_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] window_light behind a window [%i], behind a wall [%i], the glow stone [%i]",
        zox_tst_wl_lit[0], zox_tst_wl_lit[1], zox_tst_wl_emits);
    zox_tst_check(zox_tst_wl_lit[0] >= zox_tst_wl_emits - 2 * light_air_decay, "behind the window is [%i], not lit through it",
        zox_tst_wl_lit[0]);
    zox_tst_check(zox_tst_wl_lit[1] <= darklight + 4 && zox_tst_wl_lit[1] < zox_tst_wl_lit[0],
        "behind the wall is [%i], lit as if it passed light", zox_tst_wl_lit[1]);
    zox_log("[tst] [metric] window_light daytime floor beside a window [%i], in a windowless room [%i], the sky [%i]",
        zox_tst_wl_floors[0], zox_tst_wl_floors[1], sunlight);
    zox_log("[tst] [metric] window_light a cave 4 blocks in [%i], 16 in [%i]", zox_tst_wl_cave[0], zox_tst_wl_cave[1]);
    zox_tst_check(zox_tst_wl_cave[1] <= darklight + 4, "a cave 16 blocks in is lit [%i] by day", zox_tst_wl_cave[1]);
    zox_tst_check(zox_tst_wl_floors[0] >= sunlight - 3 * light_sky_decay, "a room's floor beside its window is [%i] by day",
        zox_tst_wl_floors[0]);
    zox_tst_check(zox_tst_wl_floors[1] <= darklight + 4, "a windowless room's floor is [%i] by day, not dark",
        zox_tst_wl_floors[1]);
}
