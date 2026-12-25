// a rock's mesh at a place, filling a box round it (fun/rock.c)
entity spawn_rock_mesh(ecs* world, entity parent, float3 position, uint seed, float3 half) {
    MeshVertices vertices = { 0 };
    MeshIndicies indices = { 0 };
    MeshColors colors = { 0 };
    build_rock_mesh(&vertices, &indices, &colors, seed, half, (color_rgb) { 150, 148, 156 }, (color_rgb) { 120, 158, 92 });
    return spawn_lit_mesh(world, parent, position, vertices, indices, colors);
}
