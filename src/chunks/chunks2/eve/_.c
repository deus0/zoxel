// Positions are published after parenting, including when a spawn is deferred.
static void chunk2_position_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Chunk2Position);
    static const int2 directions[] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } };
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Chunk2Position, position);
        const entity parent = zox_get_parent(world, e);
        entity neighbors[4];
        for (int j = 0; j < 4; j++) {
            neighbors[j] = find_chunk2(world, parent, int2_add(position->value, directions[j]));
        }
        entity old[4];
        const uint count = zox_get_links(world, e, Chunk2NeighborLink, old, 4);
        for (uint j = 0; j < count; j++) {
            if (old[j] != neighbors[0] && old[j] != neighbors[1] && old[j] != neighbors[2] && old[j] != neighbors[3]) {
                zox_unlink(world, e, Chunk2NeighborLink, old[j]);
                zox_unlink(world, old[j], Chunk2NeighborLink, e);
            }
        }
        for (int j = 0; j < 4; j++) {
            const entity neighbor = neighbors[j];
            if (neighbor) {
                zox_link(world, e, Chunk2NeighborLink, neighbor);
                zox_link(world, neighbor, Chunk2NeighborLink, e);
            }
        }
    }
}
