// tst: texture_snapshots, a texture graph's steps snapshotted only while previewed (StackSnapshots, sys/draw.c)
//  - the frame graph run twice: a preview (spawn_texture_preview, as the editor's graph view makes) and a plain texture
//  - the preview: a snapshot a step (NodeSnapshot children), each of its step's node in order, the last its pixels
//  - the plain texture: no snapshots
static entity zox_tst_tsnap_preview, zox_tst_tsnap_plain;
static int zox_tst_tsnap_frames;

byte zox_tst_texture_snapshots_ready(ecs* world) {
    if (!zox_tst_tsnap_frames++) {
        zox_tst_tsnap_preview = spawn_texture_preview(world, texture_graph_frame, 0, 0);
        zox_tst_tsnap_plain = spawn_texture(world, prefab_texture, int2_single(texture_preview_size));
        zox_set(zox_tst_tsnap_plain, Generate, { 0 });
        set_texture_graph(world, zox_tst_tsnap_plain, texture_graph_frame);
        return 0;
    }
    zox_tst_waiting = "both textures drawn";
    return zox_tst_tsnap_frames > 4 && !texture_generating(world, zox_tst_tsnap_preview) &&
        !texture_generating(world, zox_tst_tsnap_plain);
}

void zox_tst_texture_snapshots_check(ecs* world) {
    const GraphStack* stack = zox_get(texture_graph_frame, GraphStack);
    entity snapshots[node_stack_max];
    const uint count = zox_get_children_by_id(world, zox_tst_tsnap_preview, snapshots, node_stack_max, zox_id(NodeSnapshot));
    zox_tst_check(count == stack->count, "the preview has [%u] snapshots for [%i] steps", count, stack->count);
    for (uint i = 0; i < count && i < stack->count; i++) {
        zox_tst_check(zox_get_link(world, snapshots[i], SnapshotOfLink) == stack->steps[i].node,
            "snapshot [%u] isn't its step's node's", i);
        zox_tst_check(zox_get(snapshots[i], TextureData)->length == texture_preview_size * texture_preview_size,
            "snapshot [%u] has [%i] pixels", i, zox_get(snapshots[i], TextureData)->length);
    }
    if (count) {
        const TextureData* last = zox_get(snapshots[count - 1], TextureData);
        const TextureData* data = zox_get(zox_tst_tsnap_preview, TextureData);
        zox_tst_check(last->length == data->length && !memcmp(last->value, data->value, data->length * sizeof(color)),
            "the last snapshot isn't the preview's pixels");
    }
    entity none;
    zox_tst_check(!zox_get_children_by_id(world, zox_tst_tsnap_plain, &none, 1, zox_id(NodeSnapshot)),
        "the plain texture has snapshots");
}
