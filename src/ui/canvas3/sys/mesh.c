void set_mesh_vertices_scale3(
    MeshVertices* verts,
    const float2* new_verts,
    int length,
    float2 scale)
{
    resize_MeshVertices(verts, length);
    for (int i = 0; i < length; i++) {
        verts->value[i] = (float3) {
            new_verts[i].x * scale.x,
            new_verts[i].y * scale.y,
            0
        };
    }
}

// a 3D element's quad: its share of its canvas's height, at the canvas's scale
static void set_layout3_meshes(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(LayoutSize);
    zox_sys_in(MeshAlignment);
    zox_sys_out(MeshVertices);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(LayoutSize, size);
        zox_sys_i(MeshAlignment, alignment);
        zox_sys_o(MeshVertices, verts);
        const entity canvas = zox_get_parent_by_id(world, e, zox_id(Canvas3));
        if (!zox_valid(canvas)) {
            zox_loge("[set_layout3_meshes] Invalid [canvas]: %s", zox_getn(e));
            continue;
        }
        const float canvas_height = zox_getv(canvas, LayoutSize).y;
        const float3 canvas_scale = zox_has(canvas, Scale3) ? zox_getv(canvas, Scale3) :
            zox_has(canvas, Scale1) ? float3_single(zox_getv(canvas, Scale1)) : float3_one;
        const float2 scale = { size->value.x / canvas_height * canvas_scale.x,
            size->value.y / canvas_height * canvas_scale.y };
        set_mesh_vertices_scale3(verts, get_aligned_mesh2D(alignment->value), 4, scale);
        zox_add(e, MeshDirty);
    }
}

// as its size changes
void layout3_mesh_update_system(iter* it) {
    zox_sys_on_begin();
    set_layout3_meshes(it);
    zox_sys_on_end();
} zoxd_system(layout3_mesh_update_system);

// as it spawns
void layout3_mesh_begin_system(iter* it) {
    zox_sys_on_begin();
    set_layout3_meshes(it);
    zox_sys_on_end();
} zoxd_system(layout3_mesh_begin_system);
