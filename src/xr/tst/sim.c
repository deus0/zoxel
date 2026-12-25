// The XR simulator's test setup, and its eyes stood in a world of land (tst xr_multiview); what the eyes draw where is
//  tested on plain shapes (eye_shapes.c)
extern char zox_screenshot_request[256];
byte zox_tst_xr_sim_started = 0;

void zox_tst_xr_sim_setup() {
    terrain_size_tiny = 0;  // flat, but tiny's distance: ground to the horizon (before the
                            //  level: it's applied in its setup)
    zox_tst_level_setup();
    zox_xr_sim = 1;
    zox_xr_active = 1;
    zox_huds3D = 1;
    xr_depth_defaults(local_world);
    mesh_fade_time = 0;     // land drawn whole at once: a picture isn't of land half faded in
    xr_navigating = 1;      // the tests' flows by the stick and A (the navigator, the rays' fallback); xr_menu_hands by rays
}

// the xr camera stood at a place looking level, its sky the clear colour; the roam left tipped before: an external turn of
//  the camera must reset that too, even when its place hasn't changed
static void zox_tst_xr_sim_stand(ecs* world, float3 position) {
    zox_setv(xr_camera, Position3D, position);
    zox_setv(xr_camera, Rotation3D, float4_identity);
    zox_setv(xr_camera, LocalRotation3D, float4_identity);
    xr_roam_started = 1;
    xr_roam.euler = (float3) { -0.7f, 0, 0 };
    xr_roam_written = position;
    xr_roam_written_rotation = quaternion_from_euler(xr_roam.euler);
    xr_script_head_euler = float3_zero;
    zox_tst_lids_make_void(world, xr_camera);
}

// the xr camera stood six units above flat land looking level, its land streamed and settled
byte zox_tst_xr_sim_land_ready(ecs* world) {
    if (!zox_valid(xr_camera)) {
        zox_tst_waiting = "the xr camera";
        return 0;
    }
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    zox_tst_waiting = "the world to draw";
    if (!zox_tst_xr_sim_started) {
        zox_tst_xr_sim_started = 1;
        // stood six units above the flat ground, whose height scales with the vertical range, looking level
        const int ground = render_distance_y * (octree_size(zox_getv(terrain, NodeDepth)) - 1) / 2;
        const float eye_height = (ground + 12) * zox_getv(terrain, BlockScale);
        zox_tst_xr_sim_stand(world, (float3) { 0, eye_height, 0 });
        prefab_add_streamer(world, xr_camera);
        zox_set_link(world, xr_camera, StreamLink, terrain);
        zox_setv(xr_camera, StreamerLevel, stream_level_tunk);
    }
    if (zox_get(terrain, TerrainSpawnQueue)->count || zox_tst_chunks_busy(world, terrain)) {
        zox_tst_waiting = "the test terrain to stream and settle";
        return 0;
    }
    return 1;
}
