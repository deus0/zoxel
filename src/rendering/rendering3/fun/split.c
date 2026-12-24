// splits a body's meshes in two (MeshSplit), it and all under it, or makes them whole again (split NULL)
//  - each frame it's split: a mesh it's just picked up is too. One hidden with its chunk shows, its other half can be in view
void mesh_split_set(ecs* world, entity e, const MeshSplit* split) {
    if (split && zox_has(e, MeshSplit)) {
        *zox_getm(e, MeshSplit) = *split;
    } else if (split) {
        zox_set_data(e, MeshSplit, *split);
    } else if (zox_has(e, MeshSplit)) {
        zox_remove(e, MeshSplit);
    }
    if (split && zox_has(e, Mesh) && zox_has(e, Invisible)) {
        zox_remove(e, Invisible);
    }
    iter children = zox_children(world, e);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            mesh_split_set(world, children.entities[i], split);
        }
    }
}

// a mesh's halves to draw: 1 whole, 2 split
static inline byte mesh_split_count(const MeshSplit* split) {
    return split ? 2 : 1;
}

// a half's matrix, its plane given to the shader (split_plane) as the mesh sees it
static inline float4x4 mesh_split_begin(const MeshSplit* split, byte half, float4x4 matrix, gint split_plane) {
    if (!split) {
        return matrix;
    }
    const float4x4 model = half ? float4x4_multiply(matrix, split->carry) : matrix;
    zox_gpu_float4(split_plane, float4x4_plane_to_local(model, half ? split->there : split->here));
    return model;
}

// the next mesh drawn whole
static inline void mesh_split_end(const MeshSplit* split, gint split_plane) {
    if (split) {
        zox_gpu_float4(split_plane, float4_zero);
    }
}
