// a mesh particles are drawn as: its vertices round 0 and 1 across, each vertex's colour times the particle's
entity spawn_particle_mesh(ecs* world, const char* name, const float3* vertices, const color* colors, int vertices_length,
    const int* indicies, int indicies_length)
{
    const entity e = zox_ins(world, prefab_mesh3);
    zox_set_unique_name(e, name);
    prefab_set_mesh_vertices_float3(world, e, vertices, vertices_length);
    prefab_set_mesh_indicies(world, e, indicies, indicies_length);
    MeshColors mesh_colors = { 0 };
    resize_MeshColors(&mesh_colors, vertices_length);
    memcpy(mesh_colors.value, colors, vertices_length * sizeof(color));
    zox_set_ptr(e, MeshColors, mesh_colors);
    dispose_MeshColors(&mesh_colors);
    zox_add(e, MeshDirty);
    return e;
}

// a cube, each side a shade: a voxel's with ambient occlusion off (meshing3), half as dark. On, a model's sides are all as
//  bright, and a cube of the whole shades looked darker than the voxel it was
entity spawn_particle_mesh_cube(ecs* world) {
    color_array_d* colors = create_color_array_d(cube2_vertices_length);
    for (byte direction = 0; direction < 6; direction++) {
        add_voxel_face_colors(colors, (color_rgb) { 255, 255, 255 }, 0, direction);
    }
    for (size_t i = 0; i < colors->size; i++) {
        const byte shade = (255 + colors->data[i].r) / 2;
        colors->data[i] = (color) { shade, shade, shade, 0 };
    }
    const entity e = spawn_particle_mesh(world, "particle_cube", cube2_vertices, colors->data, cube2_vertices_length,
        cube2_indicies, cube2_indicies_length);
    dispose_color_array_d(colors);
    return e;
}

// a quad facing z, seen from behind too
entity spawn_particle_mesh_quad(ecs* world) {
    static const float3 vertices[] = { { -0.5f, -0.5f, 0 }, { 0.5f, -0.5f, 0 }, { 0.5f, 0.5f, 0 }, { -0.5f, 0.5f, 0 } };
    static const int indicies[] = { 0, 1, 2, 2, 3, 0, 0, 3, 2, 2, 1, 0 };
    const color white = { 255, 255, 255, 0 };
    return spawn_particle_mesh(world, "particle_quad", vertices, (color[]) { white, white, white, white }, 4, indicies, 12);
}
