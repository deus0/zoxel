// tst: xr_post_targets, the eyes' targets (fun/eye_target.c) on the simulator: Camera Outlines, Tonemap, Bloom and HDR
//  each turned on by its setting in VR (not greyed), both eyes drawn through their targets
//  - the start menu gone, its view moved up into an empty grey void, the slime model (tst vox_see_through's, its solid core
//    outlined) ahead, a cube 3 times past white below it (bloom's light)
//  - shots: all off (no targets), outlines, the filmic tonemap, bloom (clamped), HDR alone, all off again
//  - checks, in both eyes: no targets off, made on (half floats for the tonemap, bloom and HDR, mips for bloom), freed
//    off again; outlines darken pixels round the slime; the tonemap's curve changes the view; bloom brightens pixels
//    round the cube; HDR alone (clamped) draws as with no target (the pass one to one)
//  - no menu in the shots: its title bar's edge lay on a pixel's middle at some window sizes, and a window and a texture
//    settle that tie each its own way, a row of it drawn in one and not the other (HDR alone "changed 171 pixels")
//  - the boot's fade waited for, not counted in frames: a fast machine's first shot was taken during it, both eyes differing
//  - run: bash bsh/tst.sh xr_post_targets
#define zox_tst_xpt_shots 6
#define zox_tst_xpt_settle 20   // frames from its settings to a shot
typedef struct {
    byte outlines;
    byte tonemap;
    byte bloom;
    byte hdr;
} zox_tst_xpt_shot;
const zox_tst_xpt_shot zox_tst_xpt_shots_[zox_tst_xpt_shots] = {
    { 0, 0, 0, 0 }, { 1, 0, 0, 0 }, { 0, 2, 0, 0 }, { 0, 0, 1, 0 }, { 0, 0, 0, 1 }, { 0, 0, 0, 0 } };
int zox_tst_xpt_stage = 0;      // 0 spawning, 1 the slime's mesh, then the shots
int zox_tst_xpt_shot_ = 0;
int zox_tst_xpt_frames = 0;
entity zox_tst_xpt_slime = 0;
entity zox_tst_xpt_cube = 0;
byte zox_tst_xpt_targets[zox_tst_xpt_shots][3];     // each shot's targets: made, half floats, mips
byte* zox_tst_xpt_images[zox_tst_xpt_shots];
int2 zox_tst_xpt_size;

static inline void zox_tst_xpt_path(char* path, int size, int shot) {
    char name[32];
    snprintf(name, sizeof(name), "xr_post_targets_%i.bmp", shot);
    snprintf(path, size, "%s", zox_tst_path(name));
}

static void zox_tst_xpt_set(ecs* world, const zox_tst_xpt_shot* shot) {
    set_app_setting_byte(world, main_app, "Camera Outlines", shot->outlines);
    set_app_setting_byte(world, main_app, "Tonemap", shot->tonemap);
    set_app_setting_byte(world, main_app, "Bloom", shot->bloom);
    set_app_setting_byte(world, main_app, "HDR", shot->hdr);
}

// the view up in an empty void (the roam takes its head there), looking level
static void zox_tst_xpt_place(ecs* world) {
    zox_setv(xr_camera, Position3D, ((float3) { 0, 500, 0 }));
    zox_setv(xr_camera, Rotation3D, float4_identity);
    xr_script_head_euler = float3_zero;
    zox_tst_lids_make_void(world, xr_camera);
    zox_tst_vst_spawn(world);
}

// at offset from the head, its way
static inline float3 zox_tst_xpt_at(ecs* world, float3 offset) {
    return float3_add(zox_getv(xr_camera, Position3D), float4_rotate_float3(zox_getv(xr_camera, Rotation3D), offset));
}

// a grey wall behind, the cube 3 times past white below the slime
static void zox_tst_xpt_spawn(ecs* world) {
    const entity wall = spawn_cube(world, prefab_cube, zox_tst_xpt_at(world, (float3) { 0, 0, -8 }), 3);
    zox_setv(wall, Color, ((color) { 150, 150, 150, 255 }));
    zox_tst_xpt_cube = spawn_cube(world, prefab_cube, zox_tst_xpt_at(world, (float3) { 0, -0.5f, -2.5f }), 0.15f);
    zox_setv(zox_tst_xpt_cube, Color, ((color) { 200, 200, 200, 255 }));
    zox_setv(zox_tst_xpt_cube, Brightness, 3);
}

static byte zox_tst_xpt_slime_ready(ecs* world) {
    const entity mesh = get_max_model_mesh(world, zox_tst_vst_model);
    if (!zox_valid(mesh) || !mesh_index_count(world, mesh)) {
        return 0;
    }
    zox_tst_xpt_slime = zox_ins(world, prefab_renderer_instance);
    zox_set_link(world, zox_tst_xpt_slime, InstanceLink, mesh);
    zox_setv(zox_tst_xpt_slime, Position3D, zox_tst_xpt_at(world, (float3) { 0, 0.25f, -2.5f }));
    zox_tst_xpt_spawn(world);
    zox_setv(zox_tst_xpt_slime, Rotation3D, float4_identity);
    return 1;
}

static void zox_tst_xpt_record(int shot) {
    for (byte i = 0; i < 3; i++) {
        const xr_eye_target* t = &xr_eye_targets[i % 2];
        zox_tst_xpt_targets[shot][i] = i == 0 ? (xr_eye_targets[0].fbo && xr_eye_targets[1].fbo) : (i == 1 ? t->hdr : t->mips);
    }
    char path[256];
    zox_tst_xpt_path(path, sizeof(path), shot);
    zox_tst_xpt_images[shot] = zox_load_bmp(path, &zox_tst_xpt_size);
    zox_log("[tst] xr_post_targets shot [%i]: targets [%i] hdr [%i] mips [%i]", shot, zox_tst_xpt_targets[shot][0],
        zox_tst_xpt_targets[shot][1], zox_tst_xpt_targets[shot][2]);
}

byte zox_tst_xr_post_targets_ready(ecs* world) {
    zox_tst_step(1.0 / 60);
    if (zox_tst_xpt_stage == 0) {
        const entity menu = zox_get_link(world, zox_players[0], MenuStart);
        zox_tst_waiting = "the start menu, the boot's fade over";
        if (!zox_valid(xr_camera) || !zox_valid(menu) || zox_tst_screen_fading(world)) {
            return 0;
        }
        zox_delete(menu);
        zox_tst_xpt_place(world);
        zox_tst_xpt_stage = 1;
        return 0;
    }
    if (zox_tst_xpt_stage == 1) {
        zox_tst_waiting = "the slime's mesh";
        zox_tst_xpt_stage += zox_tst_xpt_slime_ready(world);
        return 0;
    }
    zox_tst_waiting = "the shots";
    zox_setv(xr_camera, CameraVignette, 0);
    if (zox_screenshot_request[0]) {
        return 0;
    }
    const int f = ++zox_tst_xpt_frames;
    if (f == 1) {
        zox_tst_xpt_set(world, &zox_tst_xpt_shots_[zox_tst_xpt_shot_]);
        return 0;
    }
    if (f == zox_tst_xpt_settle) {
        zox_tst_xpt_path(zox_screenshot_request, sizeof(zox_screenshot_request), zox_tst_xpt_shot_);
        return 0;
    }
    if (f > zox_tst_xpt_settle) {
        zox_tst_xpt_record(zox_tst_xpt_shot_++);
        zox_tst_progress(zox_tst_xpt_shot_);
        zox_tst_xpt_frames = 0;
        return zox_tst_xpt_shot_ == zox_tst_xpt_shots;
    }
    return 0;
}

// an eye's (0 left, 1 right) pixels a shot changes from another: darker (sign -1) or brighter (1) by over by, and the
//  mean change a channel
static int zox_tst_xpt_changed(int a, int b, byte eye, int sign, int by, float* mean) {
    const int2 size = zox_tst_xpt_size;
    const int half = size.x / 2;
    int count = 0;
    double sum = 0;
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < half; x++) {
            const byte* p = zox_tst_pixel(zox_tst_xpt_images[a], size, x + eye * half, y);
            const byte* q = zox_tst_pixel(zox_tst_xpt_images[b], size, x + eye * half, y);
            const int d = (p[0] + p[1] + p[2]) - (q[0] + q[1] + q[2]);
            count += d * sign > by * 3;
            sum += d / 3.0;
        }
    }
    *mean = sum / ((double) half * size.y);
    return count;
}

void zox_tst_xr_post_targets_check(ecs* world) {
    const char* names[4] = { "Camera Outlines", "Tonemap", "Bloom", "HDR" };
    const entity tags[4] = { zox_id(SettingCameraOutlines), zox_id(SettingTonemap), zox_id(SettingBloom), zox_id(SettingHdr) };
    for (byte i = 0; i < 4; i++) {
        const entity setting = zox_get_child_by_id(world, main_app, tags[i]);
        zox_tst_check(zox_valid(setting) && !zox_has(setting, SettingUnsupported), "[%s] is missing or greyed in VR", names[i]);
    }
    for (int i = 0; i < zox_tst_xpt_shots; i++) {
        if (!zox_tst_xpt_images[i]) {
            zox_tst_check(0, "shot [%i] wasn't saved", i);
            return;
        }
    }
    const byte (*t)[3] = zox_tst_xpt_targets;
    zox_tst_check(!t[0][0] && !t[5][0], "the targets are made with every setting off [%i] [%i]", t[0][0], t[5][0]);
    zox_tst_check(t[1][0] && !t[1][1], "outlines: targets [%i], half floats [%i] (bytes)", t[1][0], t[1][1]);
    zox_tst_check(t[2][0] && t[2][1] && !t[2][2], "tonemap: targets [%i] half floats [%i] mips [%i]", t[2][0], t[2][1], t[2][2]);
    zox_tst_check(t[3][0] && t[3][1] && t[3][2], "bloom: targets [%i] half floats [%i] mips [%i]", t[3][0], t[3][1], t[3][2]);
    zox_tst_check(t[4][0] && t[4][1] && !t[4][2], "hdr: targets [%i] half floats [%i] mips [%i]", t[4][0], t[4][1], t[4][2]);
    for (byte eye = 0; eye < 2; eye++) {
        float mean;
        const int lines = zox_tst_xpt_changed(1, 0, eye, -1, 40, &mean);
        zox_log("[tst] [metric] xr_post_targets eye [%i] outlines: [%i] pixels darker", eye, lines);
        zox_tst_check(lines > 40, "eye [%i]: outlines drew [%i] darker pixels", eye, lines);
        zox_tst_xpt_changed(2, 0, eye, 1, 0, &mean);
        zox_log("[tst] [metric] xr_post_targets eye [%i] filmic: mean change [%.1f]", eye, mean);
        zox_tst_check(fabsf(mean) > 3, "eye [%i]: the filmic tonemap changed the view by [%.1f]", eye, mean);
        const int glow = zox_tst_xpt_changed(3, 0, eye, 1, 4, &mean);
        zox_log("[tst] [metric] xr_post_targets eye [%i] bloom: [%i] pixels brighter", eye, glow);
        zox_tst_check(glow > 100, "eye [%i]: bloom brightened [%i] pixels", eye, glow);
        const int changed = zox_tst_xpt_changed(4, 0, eye, 1, 6, &mean) + zox_tst_xpt_changed(4, 0, eye, -1, 6, &mean);
        zox_log("[tst] [metric] xr_post_targets eye [%i] hdr alone: [%i] pixels changed", eye, changed);
        zox_tst_check(changed < 50, "eye [%i]: HDR alone (clamped) changed [%i] pixels, its pass isn't one to one", eye, changed);
    }
    for (int i = 0; i < zox_tst_xpt_shots; i++) {
        free(zox_tst_xpt_images[i]);
        zox_tst_xpt_images[i] = NULL;
    }
}

void zox_tsts_xr_post_targets(ecs* world) {
    zox_tst_add("xr_post_targets", zox_tst_xr_post_targets_ready, zox_tst_xr_post_targets_check, 90);
    zox_tst_set_args("xr_post_targets", "--window 640x360");    // pixels enough for outlines and bloom to count
    zox_tst_set_setup("xr_post_targets", zox_tst_xr_sim_setup, 1);
}
