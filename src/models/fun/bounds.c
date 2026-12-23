// the middle and size of a mesh, from its vertices: how far a camera stands for it to fit
void mesh_bounds(ecs* world, entity mesh, float3* centre, float* radius) {
    const MeshVertices* vertices = zox_get(mesh, MeshVertices);
    float3 lower = vertices->value[0];
    float3 upper = vertices->value[0];
    for (int i = 1; i < vertices->length; i++) {
        const float3 v = vertices->value[i];
        lower = (float3) { fminf(lower.x, v.x), fminf(lower.y, v.y), fminf(lower.z, v.z) };
        upper = (float3) { fmaxf(upper.x, v.x), fmaxf(upper.y, v.y), fmaxf(upper.z, v.z) };
    }
    *centre = float3_scale(float3_add(lower, upper), 0.5f);
    *radius = float3_length(float3_subtract(upper, lower)) * 0.5f;
    if (*radius < 0.01f) {
        *radius = 0.01f;
    }
}
