// perf: xr_perf_portals, what portals cost a headset's frame, both eyes drawn: portal_walk's room, the head still
//  - none, one in view (its other behind the player), two, two in each other as they come, and two drawn smaller, less often
//  - as perf_portals measures: each between two runs with none, twice
//  - saves xr_perf_portals_0.bmp and up, what each looks at
//  - its numbers: bash bsh/tst.sh xr_perf_portals --release --gpu, --vulkan for the gpu's own, --multiview both eyes in one pass
typedef struct {
    const char* label;
    byte pairs, behind;     // behind: its second is behind the player, out of view
    float scale;
    byte rate, depth;
    int views;              // it has, 0 for as they come
} zox_tst_xpp_run;
const zox_tst_xpp_run zox_tst_xpp_runs[] = {
    { "one in view", 1, 1, 1, 1, 1, 1 },
    { "two in view", 1, 0, 1, 1, 1, 2 },
    { "two in view, three deep", 1, 0, 1, 1, 3, 0 },
    { "two in view, half size", 1, 0, 0.5f, 1, 1, 2 },
    { "two in view, every second frame", 1, 0, 1, 2, 1, 2 },
};
const zox_tst_xpp_run zox_tst_xpp_none = { "none", 0, 0, 1, 1, 1, 0 };
#define zox_tst_xpp_count (int) (sizeof(zox_tst_xpp_runs) / sizeof(zox_tst_xpp_runs[0]))
#define zox_tst_xpp_rounds 2
#define zox_tst_xpp_steps (zox_tst_xpp_count * 2 * zox_tst_xpp_rounds + 1)    // none at the even ones
int zox_tst_xpp_at = -1, zox_tst_xpp_frame = 0;
double zox_tst_xpp_began = 0, zox_tst_xpp_ms[zox_tst_xpp_steps], zox_tst_xpp_gpu[zox_tst_xpp_steps];
entity zox_tst_xpp_portals[2];

static void zox_tst_xpp_begin(ecs* world, const zox_tst_xpp_run* run, entity terrain, float scale) {
    entity* p = zox_tst_xpp_portals;
    portal_view_scale = run->scale;
    portal_view_rate = run->rate;
    portal_view_depth = run->depth;
    for (int i = 0; i < 2; i++) {
        if (zox_valid(p[i])) {
            zox_delete(p[i]);
        }
        p[i] = run->pairs ? zox_tst_pp_portal(world, terrain, i, i && run->behind, scale) : 0;
    }
    if (p[0]) {
        portals_link(world, p[0], p[1]);
    }
}

byte zox_tst_xr_perf_portals_ready(ecs* world) {
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
        return 0;
    }
    const entity character = xr_body_character(world), terrain = local_terrain;
    if (!zox_valid(character) || !zox_valid(terrain) || !xr_body_head(world, xr_camera) || load_dark || load_lids || zox_getv(xr_camera, CameraLids) > 0) {
        zox_tst_waiting = "the headset's body, its eyes open";
        return 0;
    }
    zox_tst_progress((zox_tst_xpp_at + 1) * 10000 + zox_tst_xpp_frame++);
    const float scale = zox_getv(terrain, BlockScale);
    if (zox_tst_xpp_at < 0) {
        zox_tst_waiting = "the room";
        const float3 at = zox_getv(character, Position3D);
        if (zox_tst_xpp_frame == 1) {
            zox_tst_pw_feet = real_position_to_block_position((float3) { at.x, at.y - zox_getv(character, Bounds3D).y + scale * 0.5f, at.z }, scale);
            zox_tst_pw_build(world, terrain, zox_get_link(world, character, RealmLink));
        }
        if (zox_tst_pw_built(world, terrain)) {
            zox_tst_xpp_at = zox_tst_xpp_frame = 0;
        }
        return 0;
    }
    if (zox_tst_xpp_at >= zox_tst_xpp_steps) {
        return !zox_screenshot_request[0];
    }
    const int index = zox_tst_xpp_at / 2 % zox_tst_xpp_count;
    const zox_tst_xpp_run* run = zox_tst_xpp_at % 2 ? &zox_tst_xpp_runs[index] : &zox_tst_xpp_none;
    zox_tst_waiting = run->label;
    const float3 stood = float3_add(zox_tst_pw_at(0, 0.1f, -4, scale), (float3) { 0, zox_getv(character, Bounds3D).y, 0 });
    const float3 way = float3_sub(zox_tst_pw_at(zox_tst_pw_x - 1.5f, 0, zox_tst_pw_z - 1.5f, scale), zox_getv(xr_camera, Position3D));  // between the two
    zox_tst_pw_put(world, character, stood);
    xr_view_rotation = quaternion_from_axis_angle(float3_up, atan2f(-way.x, -way.z));
    if (zox_tst_xpp_frame == 1) {
        zox_tst_xpp_begin(world, run, terrain, scale);
    } else if (zox_tst_xpp_frame == zox_tst_pp_settle) {
        const int views = zox_tst_pw_views(world), drawn = zox_tst_pw_drawn(world);
        zox_tst_check(views == drawn && (run->views || !run->pairs ? views == run->views : views > 2), "[%s] has [%i] views, [%i] drawn", run->label, views, drawn);
        if (zox_tst_xpp_at < zox_tst_xpp_count * 2 && run->pairs) {
            char name[64];
            snprintf(name, sizeof(name), "xr_perf_portals_%i.bmp", index);
            zox_tst_pw_shoot(name);
            const int2 window = zox_getv(main_app, WindowSize);
            zox_log("[tst] xr_perf_portals [%s]: [%i] views, a window of [%ix%i]", run->label, views, window.x, window.y);
        }
    } else if (zox_tst_xpp_frame == zox_tst_pp_settle * 2) {
        zox_tst_xpp_began = get_time_ms();      // its shot's done
    } else if (zox_tst_xpp_frame > zox_tst_pp_settle * 2) {
        zox_tst_xpp_gpu[zox_tst_xpp_at] += zox_gpu_frame_ms / zox_tst_pp_frames;
    }
    if (zox_tst_xpp_frame == zox_tst_pp_settle * 2 + zox_tst_pp_frames) {
        zox_tst_xpp_ms[zox_tst_xpp_at++] = (get_time_ms() - zox_tst_xpp_began) / zox_tst_pp_frames;
        zox_tst_xpp_frame = 0;
    }
    return 0;
}

void zox_tst_xr_perf_portals_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_xpp_at == zox_tst_xpp_steps, "it stopped at run [%i]", zox_tst_xpp_at);
    for (int i = 0; i < zox_tst_xpp_count && zox_tst_xpp_at == zox_tst_xpp_steps; i++) {
        double none = 0, ms = 0, gpu_none = 0, gpu = 0;
        for (int r = 0; r < zox_tst_xpp_rounds; r++) {
            const int k = (r * zox_tst_xpp_count + i) * 2 + 1;
            ms += zox_tst_xpp_ms[k] / zox_tst_xpp_rounds;
            gpu += zox_tst_xpp_gpu[k] / zox_tst_xpp_rounds;
            none += (zox_tst_xpp_ms[k - 1] + zox_tst_xpp_ms[k + 1]) / 2 / zox_tst_xpp_rounds;
            gpu_none += (zox_tst_xpp_gpu[k - 1] + zox_tst_xpp_gpu[k + 1]) / 2 / zox_tst_xpp_rounds;
        }
        zox_log("[tst] [metric] xr_perf_portals [%s]: [%.3fms] a frame, [%+.3fms] over none's [%.3fms], the gpu [%+.3fms] over [%.3fms]",
            zox_tst_xpp_runs[i].label, ms, ms - none, none, gpu - gpu_none, gpu_none);
    }
}
