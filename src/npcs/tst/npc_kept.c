// tst: npc_kept, an npc kept (NpcKept: a pal) through its chunk's streaming, stream_npcs' world and streamer
//  - its chunk gone, it's still there, the chunk's others aren't
//  - its chunk back, its home's left empty: no second one of it; the others are home again
//  - let go and gone, its home spawns it again, of the same seed: an ordinary npc's
//  - run: bash bsh/tst.sh npc_kept
#define zox_tst_nk_away 10      // chunks off, past any streaming
entity zox_tst_nk_npc = 0;
int3 zox_tst_nk_chunk;
byte zox_tst_nk_home = 0;
lint zox_tst_nk_seed = 0;
int zox_tst_nk_stage = 0, zox_tst_nk_others = 0;

static entity zox_tst_nk_find(ecs* world) {
    entity found = 0;
    iter it = zox_children(world, zox_tst_world_terrain);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity chunk = it.entities[i];
            if (zox_valid(chunk) && zox_has(chunk, NpcSpawnZone) && int3_equals(zox_getv(chunk, ChunkPosition), zox_tst_nk_chunk)) {
                found = chunk;
            }
        }
    }
    return found;
}

// how many it has, and who's at the kept one's home
static int zox_tst_nk_count(ecs* world, entity chunk, entity* home) {
    int count = 0;
    *home = 0;
    zox_each_link(world, chunk, ChunkCharacters, npc) {
        count++;
        if (zox_valid(npc) && zox_has(npc, NpcHome) && zox_getv(npc, NpcHome) == zox_tst_nk_home) {
            *home = npc;
        }
    }
    return count;
}

static void zox_tst_nk_move(ecs* world, int chunks) {
    const entity terrain = zox_tst_world_terrain;
    const float length = octree_size(zox_getv(terrain, NodeDepth)) * zox_getv(terrain, BlockScale);
    float3 at = zox_getv(zox_tst_stream_streamer, Position3D);
    at.x += chunks * length;
    zox_setv(zox_tst_stream_streamer, Position3D, at);
    zox_tst_stream_settled = 0;
    zox_tst_stream_step++;
    zox_tst_nk_stage++;
}

byte zox_tst_npc_kept_ready(ecs* world) {
    zox_tst_stream_fades(world);
    const entity terrain = zox_tst_generated_world_ready(world);
    if (!terrain) {
        return 0;
    }
    if (!zox_tst_stream_streamer) {
        const float length = octree_size(zox_getv(terrain, NodeDepth)) * zox_getv(terrain, BlockScale);
        zox_tst_stream_streamer = spawn_streamer(world, prefab_streamer, terrain, (float3) { length * 0.5f, length, length * 0.5f });
        zox_setv(zox_tst_stream_streamer, StreamerLevel, stream_level_tunk);
        return 0;
    }
    if (!zox_tst_stream_npcs_settled(world)) {
        return 0;
    }
    entity home = 0;
    switch (zox_tst_nk_stage) {
        case 0: {
            // the busiest chunk, one of its npcs kept
            entity chunk = 0;
            int most = 0;
            iter it = zox_children(world, terrain);
            while (zox_children_next(it)) {
                for (int i = 0; i < it.count; i++) {
                    const entity e = it.entities[i];
                    if (!zox_valid(e) || !zox_has(e, NpcSpawnZone) || !zox_getv(e, NpcSpawnZone)) {
                        continue;
                    }
                    int count = 0;
                    entity last = 0;
                    zox_each_link(world, e, ChunkCharacters, npc) {
                        if (zox_valid(npc) && zox_has(npc, NpcHome)) {
                            count++;
                            last = npc;
                        }
                    }
                    if (count > most) {
                        most = count;
                        chunk = e;
                        zox_tst_nk_npc = last;
                    }
                }
            }
            zox_tst_check(chunk, "no chunk has an npc");
            if (!chunk) {
                return 1;
            }
            zox_tst_nk_chunk = zox_getv(chunk, ChunkPosition);
            zox_tst_nk_home = zox_getv(zox_tst_nk_npc, NpcHome);
            zox_tst_nk_seed = zox_getv(zox_tst_nk_npc, Seed);
            zox_tst_nk_others = zox_tst_nk_count(world, chunk, &home) - 1;
            npc_keep(world, zox_tst_nk_npc);
            zox_tst_check(int3_equals(zox_getv(zox_tst_nk_npc, HomeChunk), zox_tst_nk_chunk), "its home isn't its chunk");
            zox_tst_nk_move(world, zox_tst_nk_away);
            return 0;
        }
        case 1:
        case 3:
            zox_tst_check(!zox_valid(zox_tst_nk_find(world)), "its chunk's still there");
            zox_tst_check(zox_valid(zox_tst_nk_npc) == (zox_tst_nk_stage == 1), "%s", zox_tst_nk_stage == 1 ? "kept, it went with its chunk" : "let go, it's still there");
            if (zox_tst_nk_stage == 1 && !zox_valid(zox_tst_nk_npc)) {
                return 1;
            }
            zox_tst_nk_move(world, -zox_tst_nk_away);
            return 0;
        case 2: {
            const entity chunk = zox_tst_nk_find(world);
            zox_tst_check(zox_valid(chunk), "its chunk isn't back");
            if (!zox_valid(chunk)) {
                return 1;
            }
            const int count = zox_tst_nk_count(world, chunk, &home);
            zox_tst_check(!home || home == zox_tst_nk_npc, "its home spawned another of it");
            zox_tst_check(count - (home != 0) == zox_tst_nk_others, "[%i] others are home, not [%i]", count - (home != 0), zox_tst_nk_others);
            zox_tst_check(zox_valid(zox_tst_nk_npc) && zox_getv(zox_tst_nk_npc, Seed) == zox_tst_nk_seed, "it isn't itself");
            npc_let_go(world, zox_tst_nk_npc);
            zox_delete(zox_tst_nk_npc);
            zox_tst_nk_move(world, zox_tst_nk_away);
            return 0;
        }
        case 4: {
            const entity chunk = zox_tst_nk_find(world);
            zox_tst_check(zox_valid(chunk), "its chunk isn't back the second time");
            if (zox_valid(chunk)) {
                zox_tst_nk_count(world, chunk, &home);
                zox_tst_check(zox_valid(home) && zox_getv(home, Seed) == zox_tst_nk_seed, "let go, its home's not its own again");
            }
            zox_tst_nk_stage++;
            return 1;
        }
    }
    return 1;
}

void zox_tst_npc_kept_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_nk_stage == 5, "it stopped at stage [%i]", zox_tst_nk_stage);
}
