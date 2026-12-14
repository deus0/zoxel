// NOTE: Sets Mesh Children to build when Voxels are dirty
void chunk_sides_trigger_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        chunk_meshes_rebuild(world, e);
        if (dbg_log) {
            zox_log("Chunk Triggered Build Sides + Mesh [%s]", zox_getn(e));
        }
    }
    zox_sys_on_end();
} zoxd_system(chunk_sides_trigger_system);

// a chunk's update meshes its neighbours again (their faces against it): after edits only those on the sides they
//  touched (ChunkEditSides), an edit inside it changes no neighbour's faces (their lights relight on their own,
//  lights3/sys/trigger.c); after anything else (a load) all six
void chunk_neighbors_sides_trigger_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ChunkNeighbors);
    zox_sys_out(ChunkEditSides);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ChunkNeighbors, neighbors);
        ChunkEditSides* sides = ChunkEditSides_ ? &ChunkEditSides_[i] : NULL;
        const byte edited = sides ? sides->value : 0;
        if (sides) {
            sides->value = 0;
        }
        for (byte j = 0; j < chunk_neighbors_length; j++) {
            entity neighbor = neighbors->value[j];
            if ((edited & chunk_edit_sides_edited) && !(edited & (1 << j))) {
                continue;
            }
            if (!zox_valid(neighbor) || !zox_has(neighbor, Chunk3)) {
                if (dbg_log) {
                    zox_loge("Chunk [%s] has No Neighbor [%i]", zox_get_name(e), j);
                }
                continue;
            }
            chunk_meshes_rebuild(world, neighbor);
            if (dbg_log) {
                zox_log("Chunk [%s] Triggered Neighbors Build Sides + Mesh [%s]", zox_getn(e), zox_getn(neighbor));
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(chunk_neighbors_sides_trigger_system);
