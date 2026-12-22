// a chunk unloaded from its parent (its ChunkLinks): its neighbours now border the edge, their links to it cleared and
//  set (its OnSet: their faces against it build again), it's taken from the links and deleted. A column at once (streaming,
//  tunk_unload_system) skips up and down, those go with it; one alone (tst lod_light_flash) its six
static inline void chunk3_unload(ecs* world, entity chunk, ChunkLinks* links, int3 position, byte column) {
    const ChunkNeighbors* neighbors = zox_get(chunk, ChunkNeighbors);
    for (byte d = 0; d < chunk_neighbors_length; d++) {
        const entity neighbor = neighbors->value[d];
        if ((column && (d == direction_up || d == direction_down)) || !zox_valid(neighbor)) {
            continue;
        }
        ChunkNeighbors* back = zox_getm(neighbor, ChunkNeighbors);
        if (back->value[reverse_direction(d)] == chunk) {
            back->value[reverse_direction(d)] = 0;
            zox_modified(neighbor, ChunkNeighbors);
        }
    }
    int3_hashmap_remove(links->value, position);
    zox_delete(chunk);
}
