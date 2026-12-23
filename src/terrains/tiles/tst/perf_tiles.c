// tst: perf_tile_queries, perf_tile_bodies, 2D bodies on tiles (sys/collision.c): what a tile's read and a crowd cost
//  - the world: a floor 2 tiles deep with a wall a tile high every 12 tiles, chunks of 32 tiles at half a metre each
//  - perf_tile_queries: is a tile solid, read in one chunk, and in turns either side of a chunk's side (each looked up
//      among the terrain's) in worlds of 4 and 64 chunks; and what's read once a run for a terrain (tile_ground)
//  - perf_tile_bodies: 4096 bodies walk the floor, turned back by the walls, in worlds of 4 and 64 chunks; and fall
//      6 tiles a frame onto it; a frame's average, its slowest run and slowest frame; bytes a body
//  - checks the bodies stand on the floor's top and the reads say what the world is
//  - run: bash bsh/tst.sh perf_tile_bodies --release
#define zox_tst_tiles_bodies 4096
#define zox_tst_tiles_runs 10
#define zox_tst_tiles_frames 30
#define zox_tst_tiles_reads 100000

static byte zox_tst_tiles_at(lint seed, int2 tile) {
    (void) seed;
    if (tile.y == -1 || tile.y == -2) {
        return zox_tst_tile_rock;
    }
    return !tile.y && !(tile.x % 12) ? zox_tst_tile_rock : 0;
}

// a world this many chunks a side, its middle 0
static entity zox_tst_tiles_world(ecs* world, int side) {
    const entity realm = zox_new();
    spawn_block2(world, realm, zox_tst_tile_rock, 1, "rock", color_white, 0);
    const entity terrain = spawn_chunk2_parent(world, realm);
    zox_setv(terrain, Scale1, zox_tst_tile_scale);
    spawn_chunks2(world, terrain, int2_single(-side / 2), int2_single(side / 2 - 1), 0, zox_tst_tiles_at);
    return terrain;
}

static byte zox_tst_tiles_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_tiles_read(collider_grid2* ground, const char* what, int2 a, int2 b, int solid) {
    zox_tst_bench bench = { 0 };
    int found = 0;
    for (int run = 0; run < zox_tst_tiles_runs; run++) {
        found = 0;
        const double begin = get_time_ms();
        for (int i = 0; i < zox_tst_tiles_reads; i++) {
            const int2 tile = i % 2 ? a : b;
            found += collider_grid2_solid(ground, tile.x + (i / 2) % 4, tile.y);
        }
        zox_tst_bench_add(&bench, get_time_ms() - begin, zox_tst_tiles_reads);
    }
    zox_tst_check(found == (solid ? zox_tst_tiles_reads : 0), "[%s] read [%i] solid tiles of [%i]", what, found, zox_tst_tiles_reads);
    zox_tst_bench_log(&bench, what, "read");
}

static void zox_tst_perf_tile_queries_check(ecs* world) {
    const int sides[] = { 2, 8 };
    for (int w = 0; w < 2; w++) {
        const entity terrain = zox_tst_tiles_world(world, sides[w]);
        static collider_tree2 trees[64 + 1];
        collider_grid2 ground = { 0 };
        zox_tst_bench reads = { 0 };
        for (int run = 0; run < zox_tst_tiles_runs; run++) {
            const double begin = get_time_ms();
            for (int i = 0; i < 1000; i++) {
                ground = tile_ground(world, terrain, trees);
            }
            zox_tst_bench_add(&reads, get_time_ms() - begin, 1000);
        }
        char what[48];
        snprintf(what, sizeof(what), "terrain_read_%i_chunks", sides[w] * sides[w]);
        zox_tst_bench_log(&reads, what, "terrain");
        if (!w) {
            zox_tst_tiles_read(&ground, "tile_solid", (int2) { 1, -1 }, (int2) { 9, -2 }, 1);
            zox_tst_tiles_read(&ground, "tile_air", (int2) { 1, 5 }, (int2) { 9, 9 }, 0);
        }
        snprintf(what, sizeof(what), "tile_next_chunk_of_%i", sides[w] * sides[w]);
        zox_tst_tiles_read(&ground, what, (int2) { -5, -1 }, (int2) { 1, -1 }, 1);
        zox_delete(zox_get_parent(world, terrain));
    }
}

static void zox_tst_tiles_crowd(ecs* world, const char* what, int side, float fall) {
    const entity terrain = zox_tst_tiles_world(world, side);
    static entity bodies[zox_tst_tiles_bodies];
    const float2 half = { 0.25f, 0.475f };
    const float reach = side * chunk2_length * zox_tst_tile_scale / 2 - 2;
    for (int i = 0; i < zox_tst_tiles_bodies; i++) {
        const float x = -reach + 2 * reach * i / zox_tst_tiles_bodies;
        // over the walls, onto the floor between
        bodies[i] = zox_tst_tile_spawn(world, terrain, (float2) { x, 0.5f + half.y + 0.01f }, float2_zero);
    }
    const double previous_dt = zox_delta_time;
    zox_delta_time = 1.0 / 60.0;
    zox_tst_crowd crowd = { 0 };
    for (int frame = -30; frame < zox_tst_tiles_runs * zox_tst_tiles_frames; frame++) {
        for (int i = 0; i < zox_tst_tiles_bodies; i++) {
            Velocity2D* velocity = zox_getm(bodies[i], Velocity2D);
            Position2* position = zox_getm(bodies[i], Position2);
            if (fall) {
                // thrown down again from over the floor every 4th frame, there since it's further than its speed goes
                velocity->value = (float2) { 0, -fall };
                if ((frame + i) % 4 == 0) {
                    position->value.y += 40;
                    zox_getm(bodies[i], LastPosition2)->value = position->value;
                }
            } else {
                // its way: back from a wall and the world's sides
                const float way = velocity->value.x ? (velocity->value.x > 0 ? 1 : -1) : i % 2 ? 1 : -1;
                velocity->value.x = 4 * (float_abs(position->value.x) > reach ? (position->value.x > 0 ? -1 : 1) : way);
            }
        }
        if (frame < 0) {
            double moves_ms;
            zox_tst_physics_phase(world, &moves_ms);
        } else {
            zox_tst_crowd_step(world, &crowd, zox_tst_tiles_bodies, zox_tst_tiles_frames);
        }
    }
    zox_delta_time = previous_dt;
    int under = 0;
    for (int i = 0; i < zox_tst_tiles_bodies; i++) {
        under += !(zox_getv(bodies[i], Position2).y >= half.y - 0.001f);
        zox_delete(bodies[i]);
    }
    zox_tst_check(!under, "[%s] [%i] bodies under the floor's top", what, under);
    zox_tst_crowd_log(&crowd, what, zox_tst_tiles_bodies);
    zox_delete(zox_get_parent(world, terrain));
}

static void zox_tst_perf_tile_bodies_check(ecs* world) {
    zox_tst_tiles_crowd(world, "walk_4_chunks", 2, 0);
    zox_tst_tiles_crowd(world, "walk_64_chunks", 8, 0);
    zox_tst_tiles_crowd(world, "fall_4_chunks", 2, 180);
    zox_tst_perf("body_bytes", sizeof(Size2) + sizeof(LastPosition2) + sizeof(Grounded), "bytes a body, its box, last place and ground");
    zox_tst_perf("scratch_bytes", sizeof(collider_grid2), "bytes on a worker's stack and 16 a chunk, no heap");
}

static void zox_tsts_perf_tiles(void) {
    zox_tst_add("perf_tile_queries", zox_tst_tiles_ready, zox_tst_perf_tile_queries_check, 60);
    zox_tst_set_setup("perf_tile_queries", NULL, 1);
    zox_tst_set_perf("perf_tile_queries");
    zox_tst_add("perf_tile_bodies", zox_tst_tiles_ready, zox_tst_perf_tile_bodies_check, 60);
    zox_tst_set_setup("perf_tile_bodies", NULL, 1);
    zox_tst_set_perf("perf_tile_bodies");
}
