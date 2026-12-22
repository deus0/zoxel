// Pictures of the land (--maps-view "x,z,yaw,above;..."): a camera at each place in turn, once its land has streamed
//  - blocks and degrees: 0 looks along +z, 90 along +x, a little down; above: blocks over the ground, or the sea
//  - view_<x>_<z>_<yaw>.bmp each
#define maps_view_pitch 0.22f       // down, a length ahead
#define maps_view_settle 20         // frames with nothing left to do
char maps_views[512] = "";          // all of them
static const char* maps_view = NULL;    // those left to take
static entity maps_view_camera = 0;
static int maps_view_settled = 0;

// the terrain's chunks still generating, lighting or meshing
static int maps_view_busy(ecs* world, entity terrain) {
    int busy = zox_get(terrain, TerrainSpawnQueue)->count;
    iter it = zox_children(world, terrain);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity chunk = it.entities[i];
            if (!zox_has(chunk, Chunk3)) {
                continue;
            }
            busy += zox_has(chunk, Generating) || zox_has(chunk, ChunkLodDirty) || zox_chunk_lighting_busy(world, chunk);
            entity meshes[zox_chunk_meshes_max];
            const uint count = get_chunk_meshes(world, chunk, meshes);
            for (uint j = 0; j < count; j++) {
                busy += !zox_has(meshes[j], BuildDisabled) && (zox_has(meshes[j], BuildMesh) || zox_has(meshes[j], MeshDirty) ||
                    zox_has(meshes[j], BuildMeshColors) || zox_has(meshes[j], MeshColorsDirty));
            }
        }
    }
    return busy;
}

// the sky not its biome's yet
static byte maps_view_sky_busy(ecs* world, entity terrain) {
    const entity realm = zox_get_parent(world, terrain), game = zox_valid(realm) ? zox_get_link(world, realm, GameLink) : 0;
    const entity sky = zox_valid(game) ? zox_get_link(world, game, Skybox) : 0;
    return !zox_get_link(world, maps_view_camera, TunkLink) ||
        (zox_valid(sky) && (zox_has(sky, SkyBlendStart) || zox_getv(sky, SkyBlend) < 1));
}

// a step of it each frame, 1 once every picture is taken
static byte maps_view_step(ecs* world, entity terrain) {
    if (!maps_view) {
        maps_view = maps_views;
        // alone on the screen, no menus over it
        nohud = 1;
        const entity menu = zox_valid(main_cameras[0]) ? zox_get_link(world, main_cameras[0], RenderTextureLink) : 0;
        if (zox_valid(menu)) {
            zox_add(menu, Invisible);
        }
    }
    if (zox_screenshot_request[0]) {
        return 0;
    }
    int x, z, yaw, above;
    TerrainHeights th;
    if (sscanf(maps_view, "%i,%i,%i,%i", &x, &z, &yaw, &above) != 4 || !terrain_heights_begin(world, terrain, &th)) {
        if (maps_view[0]) {
            zox_loge("[maps] --maps-view takes x,z,yaw,above; [%s]", maps_view);
        }
        return 1;
    }
    if (!zox_valid(maps_view_camera)) {
        const float scale = zox_getv(terrain, BlockScale), turn = yaw * degreesToRadians;
        const int ground = int_max(terrain_height_at(&th, (int2) { x, z }), terrain_sea_height * render_distance_y);
        const float3 eye = { (x + 0.5f) * scale, (ground + above) * scale, (z + 0.5f) * scale };
        maps_view_camera = spawn_viewport_camera(world, main_app, eye,
            camera_look_at(eye, float3_add(eye, (float3) { sinf(turn), -maps_view_pitch, cosf(turn) })), 70, viewport_grid_cell(0, 1, 1));
        prefab_add_streamer(world, maps_view_camera);
        zox_set_link(world, maps_view_camera, StreamLink, terrain);
        zox_setv(maps_view_camera, StreamerLevel, stream_level_tunk);
        zox_add(maps_view_camera, BiomeLinker);     // its biome's sky
        maps_view_settled = 0;
        return 0;
    }
    const byte streams = zox_has(maps_view_camera, StreamDirty) || zox_has(maps_view_camera, StreamUpdate) ||
        maps_view_sky_busy(world, terrain);
    maps_view_settled = streams || maps_view_busy(world, terrain) ? 0 : maps_view_settled + 1;
    if (maps_view_settled == maps_view_settle) {
        zox_mkdirs(maps_dump_out);
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s/view_%i_%i_%i.bmp", maps_dump_out, x, z, yaw);
        return 0;
    }
    if (maps_view_settled > maps_view_settle) {     // taken: the next
        zox_delete(maps_view_camera);
        maps_view_camera = 0;
        const char* end = strchr(maps_view, ';');
        maps_view = end ? end + 1 : "";
    }
    return 0;
}
