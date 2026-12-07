entity dbg_chunk;

void select_dbg_chunk(ecs* world, entity raycaster) {
    if (!zox_valid(raycaster)) {
        return;
    }

    const RaycastVoxelData* data = zox_get(raycaster, RaycastVoxelData);
    if (!data) {
        return;
    }

    if (dbg_chunk != data->chunk) {
        dbg_chunk = data->chunk;
        if (zox_valid(dbg_chunk)) {
            zox_log("New Chunk Selected [%s]", zox_get_name(dbg_chunk));
        } else {
            zox_log("Chunk Deselected");
        }
    }
}

void refresh_dbg_chunk(ecs* world) {
    if (!zox_valid(dbg_chunk)) {
        return;
    }
    zox_add(dbg_chunk, VoxelNodeDirty);
        zox_log("Triggered VoxelNodeDirty [%s]", zox_get_name(dbg_chunk));
}


void refresh_dbg_chunk2(ecs* world) {
    if (!zox_valid(dbg_chunk)) {
        return;
    }
    zox_add(dbg_chunk, BuildMesh);
    zox_log("Triggered BuildMesh [%s]", zox_get_name(dbg_chunk));
}
