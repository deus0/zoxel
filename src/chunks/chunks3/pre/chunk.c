entity spawn_prefab_chunk(
    ecs *world,
    entity prefab)
{
    zox_prefab_child(prefab);
    zox_prefab_name("chunk");
    // Transforms
    zox_setv(e, Position3D, float3_zero);
    zox_setv(e, Rotation3D, float4_identity);
    zox_setv(e, TransformMatrix, float4x4_identity);
#ifdef zox_non_fragment_parent
    // zox_add(e, EcsParent);
#endif
    // Chunks - move to parent?
    zox_setv(e, BlockScale, default_vox_scale);
    // Events
    zox_add(e, PreInitialize);
    return e;
}
