uint debug_label_lods(
    ecs *world,
    entity player,
    char *buffer,
    uint size,
    uint index)
{
    (void) player;
    index += snprintf(buffer + index, size - index, "### Lod Settings ###\n");
    index += snprintf(buffer + index, size - index, " - vox near [%i]\n", vox_lod_near);
    index += snprintf(buffer + index, size - index, " - terrain near [%i]\n", terrain_lod_near);
    index += snprintf(buffer + index, size - index, " - terrain far [%i]]\n", terrain_lod_far);
    index += snprintf(buffer + index, size - index, " - terrain vertical [%i]\n", render_distance_y);
    index += snprintf(buffer + index, size - index, " - npcs [%i]\n", count_entities_npc(world));
    return index;
}
