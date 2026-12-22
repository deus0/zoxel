// a 2D element's quad, sized as its share of its canvas's height
static void set_layout_meshes(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(LayoutSize);
    zox_sys_in(MeshAlignment);
    zox_sys_out(MeshVertices2D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(LayoutSize, size);
        zox_sys_i(MeshAlignment, alignment);
        zox_sys_o(MeshVertices2D, verts);
        const entity canvas = zox_get_parent_by_id(world, e, zox_id(Canvas));
        if (!zox_valid(canvas)) {
            zox_loge("[set_layout_meshes] Invalid [canvas]: %s", zox_getn(e));
            continue;
        }
        const float canvas_height = zox_getv(canvas, LayoutSize).y;
        const float2 scale = { size->value.x / canvas_height, size->value.y / canvas_height };
        set_mesh_vertices_scale2D(verts, get_aligned_mesh2D(alignment->value), 4, scale);
        zox_add(e, MeshDirty);
    }
}

// as its size changes
void layout_mesh_update_system(iter* it) {
    zox_sys_on_begin();
    set_layout_meshes(it);
    zox_sys_on_end();
} zoxd_system(layout_mesh_update_system);

// as it spawns
void layout_mesh_begin_system(iter* it) {
    zox_sys_on_begin();
    set_layout_meshes(it);
    zox_sys_on_end();
} zoxd_system(layout_mesh_begin_system);
