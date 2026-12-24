// perf: perf_portals, what portals cost a frame, in portal_walk's room, the player still and looking at both its walls
//  - a pair shut, open, its views half the size, drawn every second frame; two and four pairs, four with a view each
//  - ones that do nothing: thirty two shut ones in view, sixteen open pairs behind it
//  - each between two runs with no portals, what it's over: a frame's cost drifts over a run by more than some of these. Twice
//  - its numbers: bash bsh/tst.sh perf_portals --release --gpu, the gpu's own with --vulkan
typedef struct {
    const char* label;
    byte pairs, open, behind;
    float scale;
    int rate, most, views;     // views it may have, and has
    byte depth;                // portals seen in portals, 0 for none: counted as they come
} zox_tst_pp_run;
const zox_tst_pp_run zox_tst_pp_runs[] = {
    { "one pair shut", 1, 0, 0, 1, 1, 4, 0 },
    { "one pair", 1, 1, 0, 1, 1, 4, 2 },
    { "one pair, half size", 1, 1, 0, 0.5f, 1, 4, 2 },
    { "one pair, every second frame", 1, 1, 0, 1, 2, 4, 2 },
    { "two pairs", 2, 1, 0, 1, 1, 4, 4 },
    { "four pairs", 4, 1, 0, 1, 1, 4, 4 },
    { "four pairs, a view each", 4, 1, 0, 1, 1, 8, 8 },
    { "sixteen pairs shut", 16, 0, 0, 1, 1, 4, 0 },
    { "sixteen pairs behind", 16, 1, 1, 1, 1, 4, 0 },
    { "one pair, in each other", 1, 1, 0, 1, 1, 4, 0, 3 },
};
const zox_tst_pp_run zox_tst_pp_none = { "none", 0, 0, 0, 1, 1, 4, 0 };
#define zox_tst_pp_count (int) (sizeof(zox_tst_pp_runs) / sizeof(zox_tst_pp_runs[0]))
#define zox_tst_pp_rounds 2
#define zox_tst_pp_steps (zox_tst_pp_count * 2 * zox_tst_pp_rounds + 1)    // none at the even ones
#define zox_tst_pp_settle 60
#define zox_tst_pp_frames 240
int zox_tst_pp_at = -1, zox_tst_pp_frame = 0;
double zox_tst_pp_began = 0, zox_tst_pp_ms[zox_tst_pp_steps];
double zox_tst_pp_cpu[zox_tst_pp_steps], zox_tst_pp_gpu[zox_tst_pp_steps];    // the portals' own systems, the gpu's frame (vulkan)
entity zox_tst_pp_portals[32];

// a pair's two: across the walls, or in rows behind the player
static entity zox_tst_pp_portal(ecs* world, entity terrain, int i, byte behind, float scale) {
    const int pair = i / 2;
    const byte second = i % 2;
    const float along = 2.4f * (pair % 4), up = 2 + (pair / 4) * 1.5f;
    const float3 at = behind ? zox_tst_pw_at(-3 - second * 3, up, -14 - along, scale) :
        second ? zox_tst_pw_at(9 - along, up, zox_tst_pw_z, scale) : zox_tst_pw_at(zox_tst_pw_x, up, 5 - along, scale);
    return spawn_portal(world, prefab_portal, terrain, at, quaternion_from_normal_up(second ? (float3) { 0, 0, -1 } : (float3) { -1, 0, 0 }, float3_up),
        portal_door_size, portal_cast_colors[second], 0);
}

static double zox_tst_pp_systems_ms(ecs* world) {
    double ms = 0;
    for (int i = 0; i < zox_tst_profile_systems_count; i++) {
        const char* name = zox_get_name(zox_tst_profile_systems[i].system);
        ms += name && !strncmp(name, "portal_", 7) ? zox_tst_profile_systems[i].frame_ms : 0;
    }
    return ms;
}

byte zox_tst_perf_portals_ready(ecs* world) {
    zox_tst_profile_frame(world);
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    zox_tst_progress((zox_tst_pp_at + 1) * 10000 + zox_tst_pp_frame++);
    const entity character = zox_tst_player_character(world), terrain = local_terrain;
    const float scale = zox_getv(terrain, BlockScale);
    entity* p = zox_tst_pp_portals;
    if (zox_tst_pp_at < 0) {
        zox_tst_waiting = "the room";
        const float3 at = zox_getv(character, Position3D);
        if (zox_tst_pp_frame == 1) {
            zox_tst_pw_feet = real_position_to_block_position((float3) { at.x, at.y - zox_getv(character, Bounds3D).y + scale * 0.5f, at.z }, scale);
            zox_tst_pw_build(world, terrain, zox_get_link(world, character, RealmLink));
            zox_tst_pw_time = zox_current_time;
        }
        if (zox_current_time - zox_tst_pw_time < 5) {
            return 0;
        }
        zox_tst_pp_at = 0;
        zox_tst_pp_frame = 0;
        return 0;
    }
    if (zox_tst_pp_at >= zox_tst_pp_steps) {
        return 1;
    }
    const zox_tst_pp_run* run = zox_tst_pp_at % 2 ? &zox_tst_pp_runs[zox_tst_pp_at / 2 % zox_tst_pp_count] : &zox_tst_pp_none;
    zox_tst_waiting = run->label;
    zox_setv(character, Position3D, float3_add(zox_tst_pw_at(0, 0.1f, -4, scale), (float3) { 0, zox_getv(character, Bounds3D).y, 0 }));
    zox_setv(character, Velocity3D, float3_zero);
    zox_tst_pw_face(world, character, zox_tst_pw_at(zox_tst_pw_x - 2, 3, zox_tst_pw_z - 1, scale));
    if (zox_tst_pp_frame == 1) {
        portal_view_scale = run->scale;
        portal_view_rate = run->rate;
        portal_views_most = run->most;
        portal_view_depth = run->depth ? run->depth : 1;
        for (int i = 0; i < 32; i++) {
            if (zox_valid(p[i])) {
                zox_delete(p[i]);
            }
            p[i] = i < run->pairs * 2 ? zox_tst_pp_portal(world, terrain, i, run->behind, scale) : 0;
            if (run->open && i % 2 && p[i]) {
                portals_link(world, p[i - 1], p[i]);
            }
        }
    } else if (zox_tst_pp_frame == zox_tst_pp_settle) {
        zox_tst_check(run->depth ? zox_tst_pw_views(world) > 2 : zox_tst_pw_views(world) == run->views, "[%s] has [%i] views", run->label, zox_tst_pw_views(world));
        zox_tst_pp_began = get_time_ms();
    } else if (zox_tst_pp_frame > zox_tst_pp_settle) {
        zox_tst_pp_cpu[zox_tst_pp_at] += zox_tst_pp_systems_ms(world) / zox_tst_pp_frames;
        zox_tst_pp_gpu[zox_tst_pp_at] += zox_gpu_frame_ms / zox_tst_pp_frames;
    }
    if (zox_tst_pp_frame == zox_tst_pp_settle + zox_tst_pp_frames) {
        zox_tst_pp_ms[zox_tst_pp_at++] = (get_time_ms() - zox_tst_pp_began) / zox_tst_pp_frames;
        zox_tst_pp_frame = 0;
    }
    return 0;
}

void zox_tst_perf_portals_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_pp_at == zox_tst_pp_steps, "it stopped at run [%i]", zox_tst_pp_at);
    if (zox_tst_pp_at < zox_tst_pp_steps) {
        return;
    }
    for (int i = 0; i < zox_tst_pp_count; i++) {
        double none = 0, ms = 0, cpu = 0, gpu_none = 0, gpu = 0;
        for (int r = 0; r < zox_tst_pp_rounds; r++) {
            const int k = (r * zox_tst_pp_count + i) * 2 + 1;
            ms += zox_tst_pp_ms[k] / zox_tst_pp_rounds;
            cpu += zox_tst_pp_cpu[k] / zox_tst_pp_rounds;
            gpu += zox_tst_pp_gpu[k] / zox_tst_pp_rounds;
            none += (zox_tst_pp_ms[k - 1] + zox_tst_pp_ms[k + 1]) / 2 / zox_tst_pp_rounds;
            gpu_none += (zox_tst_pp_gpu[k - 1] + zox_tst_pp_gpu[k + 1]) / 2 / zox_tst_pp_rounds;
        }
        zox_log("[tst] [metric] perf_portals [%s]: [%.3fms] a frame, [%+.3fms] over none, the portals' systems [%.3fms], the gpu [%+.3fms] over [%.3fms]",
            zox_tst_pp_runs[i].label, ms, ms - none, cpu, gpu - gpu_none, gpu_none);
    }
}
