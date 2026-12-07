uint debug_ui_chunk3(ecs *world, const char* label, entity chunk, char *buffer, uint size, uint index) {
    if (!zox_valid(chunk)) {
        index += snprintf(buffer + index, size - index, "![%s] Chunk\n", label);
        return index;
    }
    int3 cposition = zox_getv(chunk, ChunkPosition);
    byte ndepth = zox_getv(chunk, NodeDepth);
    byte rdepth = zox_getv(chunk, RenderDepth);
    byte disabled = zox_getv(chunk, Invisible);
    byte rdistance = zox_getv(chunk, RenderDistance);
    index += snprintf(buffer + index, size - index, "[%s] Chunk [%s]\n", label, zox_get_name(chunk));
    index += snprintf(buffer + index, size - index, "   + pos [%ix%ix%i]\n", cposition.x, cposition.y, cposition.z);
    index += snprintf(buffer + index, size - index, "   + ndepth [%i]\n", ndepth);
    index += snprintf(buffer + index, size - index, "   + rdepth [%i]\n", rdepth);
    index += snprintf(buffer + index, size - index, "   + rvisible [%i]\n", !disabled);
    index += snprintf(buffer + index, size - index, "   + rdistance [%i]\n", rdistance);
    const ChunkNeighbors* neighbors = zox_get(chunk, ChunkNeighbors);
    for (byte i = 0; i < 6; i++) {
        entity n = neighbors->value[i];
        if (!zox_valid(n) || !zox_has(n, RenderDepth)) {
            continue;
        }
        byte nrdepth = zox_getv(n, RenderDepth);
        index += snprintf(buffer + index, size - index, "   + n [%i] rdepth [%i]\n", i, nrdepth);
    }
    return index;
}

uint debug_ui_raycast_chunk3(ecs *world, entity raycaster, char *buffer, uint size, uint index) {
    if (!zox_valid(raycaster)) {
        index += snprintf(buffer + index, size - index, "Invalid raycaster.\n");
        return index;
    }
    const RaycastVoxelData* data = zox_get(raycaster, RaycastVoxelData);
    if (!data) {
        index += snprintf(buffer + index, size - index, "[%s] has no raycast data\n", zox_get_name(raycaster));
        return index;
    }
    index = debug_ui_chunk3(world, "selected", dbg_chunk, buffer, size, index);
    if (data->chunk != dbg_chunk) {
        index = debug_ui_chunk3(world, "highlighted", data->chunk, buffer, size, index);
    }
    if (!zox_valid(dbg_chunk)) {
        if (zox_valid(data->chunk)) {
            index += snprintf(buffer + index, size - index, "Press [f] to select a chunk!\n");
        } else {
            index += snprintf(buffer + index, size - index, "Aim at a chunk!\n");
        }
    }
    return index;
}
