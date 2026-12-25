// kept npcs (NpcKept: a pal, one a ball has): streaming leaves them be, and their home doesn't spawn them again
//  - their home's their chunk's place (HomeChunk) and their index there (NpcHome), both saved with them: known once the
//    chunk's gone and come back, or in another session
void npc_keep(ecs* world, entity e) {
    entity home = 0;
    zox_each_linked(world, ChunkCharacters, e, chunk) {
        home = chunk;
    }
    if (zox_valid(home) && zox_has(home, ChunkPosition)) {
        zox_setv(e, HomeChunk, zox_getv(home, ChunkPosition));
    }
    zox_add(e, NpcKept);
}

// streamed as any npc again
void npc_let_go(ecs* world, entity e) {
    zox_remove(e, NpcKept);
    zox_remove(e, HomeChunk);
}

// the homes of a realm's chunk whose npcs are kept, a bit each from first on, count of them (32 at most a word)
void npc_homes_kept(ecs* world, entity realm, entity chunk, uint first, uint count, uint* bits) {
    if (!zox_has(chunk, ChunkPosition)) {
        return;
    }
    const int3 place = zox_getv(chunk, ChunkPosition);
    zox_each_begin(NpcKept);
        if (!zox_has(e, HomeChunk) || !zox_has(e, NpcHome) || !int3_equals(zox_getv(e, HomeChunk), place) ||
            zox_get_link(world, e, RealmLink) != realm)
        {
            continue;
        }
        const uint home = zox_getv(e, NpcHome);
        if (home >= first && home < first + count) {
            bits[(home - first) / 32] |= 1u << ((home - first) & 31);
        }
    zox_each_end();
}
