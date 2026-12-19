extern char zox_screenshot_request[256];
byte zox_tst_clouds_stage = 0;
double zox_tst_clouds_time = 0;
entity zox_tst_cloud = 0;
float3 zox_tst_cloud_start;
float zox_tst_clouds_ground = 0;

// the share of cloud pixels (brighter than its sky) in a band above the middle of the screenshot, -1 without one
float zox_tst_clouds_share(const char* path) {
    int2 size;
    byte* rgb = zox_load_bmp(path, &size);
    if (!rgb) {
        return -1;
    }
    const int band_from = size.y * 15 / 100, band = size.y * 45 / 100;
    const int pixels = (band - band_from) * size.x;
    byte* bright = malloc(pixels > 0 ? pixels : 1);
    int total = 0, cloud = 0;
    int counts[256] = { 0 };
    for (int i = 0; i < pixels; i++) {
        const byte* pixel = &rgb[((size_t) band_from * size.x + i) * 3];
        bright[total] = (pixel[0] + pixel[1] + pixel[2]) / 3;
        counts[bright[total++]]++;
    }
    free(rgb);
    // clouds: clearly brighter than the band's middle (its sky): they take the sky's light now (pink in a red
    //  dawn), not grey
    int median = 0;
    for (int seen = 0; median < 255 && seen + counts[median] < total / 2; median++) {
        seen += counts[median];
    }
    for (int i = 0; i < total; i++) {
        cloud += bright[i] > median * 1.15f + 6;
    }
    free(bright);
    return total ? 100.0f * cloud / total : 0;
}

// the share of cloud pixels in that band either side of its sky (a fixture's clouds are unlit, darker than its sky)
float zox_tst_clouds_contrast(const char* path) {
    int2 size;
    byte* rgb = zox_load_bmp(path, &size);
    if (!rgb) {
        return -1;
    }
    const int band_from = size.y * 15 / 100, band = size.y * 45 / 100;
    const int pixels = (band - band_from) * size.x;
    int counts[256] = { 0 };
    for (int i = 0; i < pixels; i++) {
        const byte* pixel = &rgb[((size_t) band_from * size.x + i) * 3];
        counts[(pixel[0] + pixel[1] + pixel[2]) / 3]++;
    }
    int median = 0;
    for (int seen = 0; median < 255 && seen + counts[median] < pixels / 2; median++) {
        seen += counts[median];
    }
    int cloud = 0;
    for (int b = 0; b < 256; b++) {
        cloud += abs(b - median) > median * 0.3f + 10 ? counts[b] : 0;   // past the film grain (a clear sky reads 0.2%)
    }
    free(rgb);
    return pixels > 0 ? 100.0f * cloud / pixels : 0;
}
// a realm's clouds, the first in first
int zox_tst_realm_clouds(ecs* world, entity realm, entity* first) {
    int count = 0;
    ecs_iter_t children = zox_children(world, realm);
    while (ecs_children_next(&children)) {
        for (int i = 0; i < children.count; i++) {
            if (zox_has(children.entities[i], Cloud)) {
                if (!count && first) {
                    *first = children.entities[i];
                }
                count++;
            }
        }
    }
    return count;
}


// tst: cloud_cleanup, clouds' replacement mesh arrays are copied into their entities and temporaries freed
static void zox_tst_cloud_cleanup_round(ecs* world) {
    const entity realm = zox_new();
    const entity cloud = zox_new();
    zox_set_parent(world, cloud, realm);
    float3 vertices[cube2_vertices_length];
    memcpy(vertices, cube2_vertices, sizeof(vertices));
    prefab_set_mesh_vertices_float3(world, cloud, vertices, cube2_vertices_length);
    zox_tst_check(zox_has(cloud, MeshVertices) && zox_get(cloud, MeshVertices)->length == cube2_vertices_length,
        "a cloud has no replacement mesh");
    zox_delete(realm);
    zox_tst_check(!zox_valid(cloud), "a cloud outlived its realm");
}

static byte zox_tst_cloud_cleanup_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_cloud_cleanup_check(ecs* world) {
    for (int i = 0; i < 2; i++) {
        zox_tst_cloud_cleanup_round(world);
    }
    const lint before = zox_tst_move_heap();
    for (int i = 0; i < 8; i++) {
        zox_tst_cloud_cleanup_round(world);
    }
    const lint grew = zox_tst_move_heap() - before;
    zox_log("[tst] [metric] cloud_cleanup heap grew [%lld] over [8] rounds", (long long) grew);
    if (zox_tst_move_heap_available) {
        zox_tst_check(grew < zox_tst_move_slack, "cloud cleanup heap grew [%lld]", (long long) grew);
    }
}

// tst: cloud_field, a realm's clouds (clouds_spawn_system, cloud_drift_system) without a level: a bare listener, its
//  terrain and realm, the cloud shader (a renderer)
//  - a frame on: at least clouds_count clouds, the realm's children, high (clouds_height in its block scale), around the
//      listener; the realm's CloudCentre on it; the same seed again (another realm) the same first cloud
//  - frames on: it moves with the wind, level, a frame's delta at most; one moved past the field's edge wraps to its other side
//  - then a camera at the listener looking up: the clouds drawn, clearly brighter than its sky (zox_tst_clouds_share,
//    tst/cloud_field.bmp), as a player sees them (the game's sky_clouds was this on a whole realm)
static entity zox_tst_cf_realms[2], zox_tst_cf_first[2], zox_tst_cf_listener;
static float3 zox_tst_cf_last;
static int zox_tst_cf_stage;
static entity zox_tst_cf_camera;
static uint zox_tst_cf_passes;
static const float3 zox_tst_cf_centre = { 100, 0, -50 };
static const float zox_tst_cf_scale = 0.5f;

static entity zox_tst_cf_realm(ecs* world) {
    const entity realm = zox_new();
    zox_setv(realm, Seed, 777);
    zox_setv(realm, GenerateRealm, zox_generate_realm_none);
    const entity terrain = zox_new();
    zox_set_link(world, terrain, RealmLink, realm);
    zox_setv(terrain, BlockScale, zox_tst_cf_scale);
    const entity listener = zox_new();
    zox_add(listener, SoundListener);
    zox_setv(listener, Position3D, zox_tst_cf_centre);
    zox_set_link(world, listener, StreamLink, terrain);
    zox_tst_cf_listener = listener;
    return realm;
}

static byte zox_tst_cloud_field_ready(ecs* world) {
    zox_tst_progress(zox_tst_cf_stage);
    if (zox_tst_cf_stage == 0) {
        zox_tst_waiting = "the cloud shader";
        if (!zox_valid(shader_cloud) || !zox_getv(shader_cloud, ShaderGPULink).x) {
            return 0;
        }
        for (int i = 0; i < 2; i++) {
            zox_tst_cf_realms[i] = zox_tst_cf_realm(world);
        }
        zox_tst_cf_stage = 1;
        return 0;
    }
    if (zox_tst_cf_stage == 1) {
        for (int r = 0; r < 2; r++) {
            const int count = zox_tst_realm_clouds(world, zox_tst_cf_realms[r], &zox_tst_cf_first[r]);
            zox_tst_check(count >= clouds_count, "realm [%i] has [%i] clouds, under [%i]", r, count, clouds_count);
            zox_tst_check(zox_has(zox_tst_cf_realms[r], CloudCentre) &&
                float3_distance(zox_getv(zox_tst_cf_realms[r], CloudCentre), zox_tst_cf_centre) < 0.01f,
                "realm [%i]'s cloud centre isn't its listener", r);
        }
        if (!zox_valid(zox_tst_cf_first[0]) || !zox_valid(zox_tst_cf_first[1])) {
            return 1;
        }
        const float3 a = zox_getv(zox_tst_cf_first[0], Position3D), b = zox_getv(zox_tst_cf_first[1], Position3D);
        zox_tst_check(float3_distance(a, b) < 0.01f, "the same seed's first clouds are at [%.1f %.1f %.1f] and [%.1f %.1f %.1f]",
            a.x, a.y, a.z, b.x, b.y, b.z);
        zox_tst_check(a.y >= clouds_height * zox_tst_cf_scale, "a cloud is at [%.1f], under [%.1f]", a.y, clouds_height * zox_tst_cf_scale);
        zox_tst_check(fabsf(a.x - zox_tst_cf_centre.x) <= clouds_field + 64 && fabsf(a.z - zox_tst_cf_centre.z) <= clouds_field + 64,
            "a cloud at [%.1f %.1f] is far from its listener", a.x, a.z);
        // the second realm's first cloud just past the field's edge, it wraps
        float3 past = b;
        past.x = zox_tst_cf_centre.x + clouds_field + 0.01f;
        zox_setv(zox_tst_cf_first[1], Position3D, past);
        zox_tst_cf_last = a;
        zox_tst_cf_stage = 2;
        return 0;
    }
    if (zox_tst_cf_stage == 5) {
        // looking up from the listener, pitched as a player looks at the sky
        nohud = 1;  // the boot menu's title over the sky isn't a cloud
        const entity game_view = zox_valid(main_cameras[0]) ? zox_get_link(world, main_cameras[0], RenderTextureLink) : 0;
        if (zox_valid(game_view)) {
            zox_setv(game_view, Invisible, 1);
        }
        const float3 eye = float3_add(zox_tst_cf_centre, (float3) { 0, 1, 0 });
        const float3 target = float3_add(eye, (float3) { 0, clouds_height * zox_tst_cf_scale, clouds_height * zox_tst_cf_scale });
        zox_tst_cf_camera = spawn_viewport_camera(world, main_app, eye, camera_look_at(eye, target), 60,
            viewport_grid_cell(0, 1, 1));
        zox_tst_cf_passes = zox_tst_camera_render_passes;
        zox_tst_cf_stage = 6;
        return 0;
    }
    if (zox_tst_cf_stage == 6) {
        zox_tst_waiting = "the clouds drawn by a camera looking up";
        if (zox_has(zox_tst_cf_camera, Initialize) || zox_has(zox_tst_cf_camera, PreInitialize) ||
            zox_tst_camera_render_passes < zox_tst_cf_passes + 3)
        {
            return 0;
        }
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("cloud_field.bmp"));
        zox_tst_cf_stage = 7;
        return 0;
    }
    if (zox_tst_cf_stage == 7) {
        zox_tst_waiting = "the clouds' screenshot";
        return !zox_screenshot_request[0];
    }
    const float3 now = zox_getv(zox_tst_cf_first[0], Position3D);
    // along the wind, level, at most a frame's delta of it (capped at 0.1s, max_zox_delta_time): its deltas are its frames' own
    const float3 moved = float3_subtract(now, zox_tst_cf_last);
    const float3 wind = float3_normalize(cloud_wind);
    const float along = float3_dot(moved, wind);
    const float aside = float3_length(float3_subtract(moved, float3_scale(wind, along)));
    zox_tst_check(along > 0 && along <= float3_length(cloud_wind) * 0.1f + 0.0001f && aside < 0.0005f,
        "a cloud moved [%.4f %.4f %.4f], not with the wind [%.2f %.2f %.2f]", moved.x, moved.y, moved.z,
        cloud_wind.x, cloud_wind.y, cloud_wind.z);
    zox_tst_cf_last = now;
    zox_tst_cf_stage++;
    return 0;
}

static void zox_tst_cloud_field_check(ecs* world) {
    const float x = zox_getv(zox_tst_cf_first[1], Position3D).x;
    zox_tst_check(x < zox_tst_cf_centre.x, "a cloud past the field's edge [%.1f] didn't wrap round its centre [%.1f]",
        x, zox_tst_cf_centre.x);
    const float share = zox_tst_clouds_contrast(zox_tst_path("cloud_field.bmp"));
    zox_tst_check(share >= 0, "no cloud_field.bmp screenshot");
    zox_tst_check(share > 5, "no cloud seen looking up, [%.2f%%] of the band", share);
    zox_log("[tst] [metric] cloud_field [%.1f%%] of the sky band is cloud", share);
}

void zox_tsts_clouds(ecs* world) {
    zox_tst_add("cloud_field", zox_tst_cloud_field_ready, zox_tst_cloud_field_check, 20);
    zox_tst_set_args("cloud_field", "--window 128x128");
    zox_tst_set_setup("cloud_field", zox_tst_renderer_setup_or(NULL), 1);
    zox_tst_set_app("cloud_field");
    zox_tst_add("cloud_cleanup", zox_tst_cloud_cleanup_ready, zox_tst_cloud_cleanup_check, 30);
    zox_tst_set_setup("cloud_cleanup", NULL, 1);
}
