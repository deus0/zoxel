// tst: home_signs, every home of a town has one sign by its door with its name on it (build_home_sign, towns/fun/home.c)
//  - a town's homes spawned (spawn_home), each way, small and deep, of each type their seeds give: each named, the same
//    from the same seed
//  - each built (build_home): one sign, at eye height, beside its door, a wall behind it, nothing where it hangs, its
//    front out as its door
//  - its words in the block data of the chunk its cell is in, a home up to that chunk's edge found for it (town_homes_in)
//  - run: bash bsh/tst.sh home_signs
#define zox_tst_hs_sign 12
#define zox_tst_hs_count 16

byte zox_tst_home_signs_ready(ecs* world) {
    (void) world;
    return 1;
}

static inline void zox_tst_hs_check_home(ecs* world, entity region, entity home, lint seed) {
    char name[64];
    generate_name(seed, name);
    const TownHome h = town_home(world, home);
    zox_tst_check(h.name && !strcmp(h.name, name), "a home is named [%s], not its seed's [%s]", h.name ? h.name : "none", name);
    const HomeBlocks blocks = { .wall = zox_tst_hf_wall, .floor = zox_tst_hf_floor, .roof = 3, .bed = zox_tst_hf_bed,
        .filler = zox_tst_hf_filler, .door = 10, .door_filler = 11, .table = zox_tst_hf_table, .table_lamp = zox_tst_hf_lamp,
        .stairs = zox_tst_hf_stairs, .window = zox_tst_hf_window, .sign = zox_tst_hs_sign };
    const byte wall = home_type(h.style)->wooden ? blocks.roof : blocks.wall;
    Building b;
    int3 glow;
    build_home(&b, &h, &blocks, &glow);
    int signs = 0;
    int3 at = int3_zero;
    for (int i = 0; i < b.pieces_count; i++) {
        if (b.pieces[i].block == zox_tst_hs_sign) {
            signs++;
            at = b.pieces[i].at;
        }
    }
    zox_tst_check(signs == 1, "[%s] has [%i] signs", name, signs);
    // its front, and what's a block behind it and a block to each side of that, in the world
    const int3 front = block_direction_offset(block_data_direction(zox_tst_hf_data(&b, at)), (int3) { 0, 0, 1 });
    const int2 out = build_turn(h.facing, 0, 1);
    const int3 behind = int3_sub(at, front);
    const int doors = (zox_tst_hf_at(&b, (int3) { behind.x + front.z, behind.y, behind.z + front.x }) == 11) +
        (zox_tst_hf_at(&b, (int3) { behind.x - front.z, behind.y, behind.z - front.x }) == 11);
    zox_tst_check(front.x == out.x && front.z == out.y, "[%s]'s sign faces [%i %i], its door [%i %i]", name, front.x, front.z, out.x, out.y);
    zox_tst_check(at.y == h.floor + 3 && zox_tst_hf_at(&b, behind) == wall && doors == 1 && zox_tst_build_at(&b, at) <= 0,
        "[%s]'s sign at [%i %i %i] has [%i] behind it, [%i] doors beside it", name, at.x, at.y, at.z, zox_tst_hf_at(&b, behind), doors);
    // a chunk starting at its cell, past the home's walls
    const byte depth = 4, length = 16;
    const int3 chunk = { at.x - (front.x < 0 ? length - 1 : 0), at.y & ~15, at.z - (front.z < 0 ? length - 1 : 0) };
    TownHome homes[town_homes_max];
    const byte count = town_homes_in(world, region, (int2) { chunk.x, chunk.z },
        (int2) { chunk.x + length - 1, chunk.z + length - 1 }, homes);
    byte found = 0;
    for (byte i = 0; i < count; i++) {
        found |= int2_equals(homes[i].center, h.center);
    }
    zox_tst_check(found, "[%s] isn't found for the chunk of its sign", name);
    VoxelNode voxels = { 0 };
    BlockDatas datas = { 0 };
    build_in_chunk(&voxels, &datas, depth, chunk, 1, length, &b);
    const byte3 local = int3_to_byte3(int3_sub(at, chunk));
    char words[64];
    get_block_data_words(&datas, local, words, sizeof(words));
    zox_tst_check(getv_VoxelNode(&voxels, depth, local) == zox_tst_hs_sign && !strcmp(words, name),
        "[%s]'s sign in its chunk holds [%i] and says [%s]", name, getv_VoxelNode(&voxels, depth, local), words);
    close_VoxelNode(&voxels);
    free(datas.value);
}

void zox_tst_home_signs_check(ecs* world) {
    const entity region = zox_new();
    const entity town = zox_new();
    zox_add(town, Town);
    zox_set_parent(world, town, region);
    entity homes[zox_tst_hs_count];
    for (int i = 0; i < zox_tst_hs_count; i++) {
        const byte2 size = i & 4 ? (byte2) { 10, 10 } : (byte2) { 4, 6 };
        homes[i] = spawn_home(world, prefab_home, town, 666 + i * 7, (int2) { 40 * i - 300, 40 - 9 * i }, size, 20, i & 3);
    }
    for (int i = 0; i < zox_tst_hs_count; i++) {
        zox_tst_hs_check_home(world, region, homes[i], 666 + i * 7);
    }
    zox_delete(region);
}
