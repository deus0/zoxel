// its quad, a metre a side, facing +z: drawn as big as its Size2
static const int portal_indicies[] = { 0, 1, 2, 0, 2, 3 };
static const float3 portal_vertices[] = { { -0.5f, -0.5f, 0 }, { 0.5f, -0.5f, 0 }, { 0.5f, 0.5f, 0 }, { -0.5f, 0.5f, 0 } };

// a portal: placed by its spawner (never its parent's transform), it lasts until it's destroyed (DestroyInTime for less)
entity spawn_prefab_portal(ecs* world) {
    zox_prefab();
    zox_prefab_name("portal");
    zox_add(e, Portal);
    zox_add(e, DisableParentTransform);
    zox_setv(e, Position3D, float3_zero);
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_setv(e, Size2, portal_door_size);
    zox_setv(e, PortalOpened, 1);
    zox_setv(e, Color, color_white);
    zox_add(e, Mesh);
    zox_setv(e, MeshIndicies, 0);
    zox_setv(e, MeshVertices, 0);
    zox_set(e, MeshGPULink, { { 0, 0 } });
    zox_setv(e, MeshRenderCount, 0);    // drawn once uploaded (mesh_update_system sets it)
    prefab_set_mesh_indicies(world, e, portal_indicies, 6);
    prefab_set_mesh_vertices_float3(world, e, portal_vertices, 4);
    // a streamer only while someone's by its other (sys/stream.c)
    prefab_add_streamer(world, e);
    zox_remove(e, Streamer);
    zox_setv(e, StreamerLevel, stream_level_tunk);
    zox_setv(e, StreamerFar, portal_stream_far);
    zox_add(e, PreInitialize);
    zox_add(e, MeshDirty);
    return e;
}
