// perf: perf_portals, what portals cost a frame, in portal_walk's room, the player still and looking at both its walls
//  - two shut, two open, then the open ones with views half the size, and drawn every second frame; no portals first and
//    last, what the others are over
//  - its numbers: bash bsh/tst.sh perf_portals --release --gpu, the gpu's own with --vulkan
typedef struct {
    const char* label;
    byte portals, open;
    float scale;
    int rate;
} zox_tst_pp_run;
const zox_tst_pp_run zox_tst_pp_runs[] = {
    { "none", 0, 0, 1, 1 },
    { "two shut", 1, 0, 1, 1 },
    { "two open", 1, 1, 1, 1 },
    { "two open, half size", 1, 1, 0.5f, 1 },
    { "two open, every second frame", 1, 1, 1, 2 },
    { "none again", 0, 0, 1, 1 },
};
#define zox_tst_pp_count (int) (sizeof(zox_tst_pp_runs) / sizeof(zox_tst_pp_runs[0]))
#define zox_tst_pp_settle 60
#define zox_tst_pp_frames 240
int zox_tst_pp_at = -1, zox_tst_pp_frame = 0;
double zox_tst_pp_began = 0, zox_tst_pp_ms[zox_tst_pp_count];
double zox_tst_pp_cpu[zox_tst_pp_count], zox_tst_pp_gpu[zox_tst_pp_count];    // the portals' own systems, the gpu's frame (vulkan)
entity zox_tst_pp_portals[2];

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
    if (zox_tst_pp_at >= zox_tst_pp_count) {
        return 1;
    }
    const zox_tst_pp_run* run = &zox_tst_pp_runs[zox_tst_pp_at];
    zox_tst_waiting = run->label;
    zox_setv(character, Position3D, float3_add(zox_tst_pw_at(0, 0.1f, -4, scale), (float3) { 0, zox_getv(character, Bounds3D).y, 0 }));
    zox_setv(character, Velocity3D, float3_zero);
    zox_tst_pw_face(world, character, zox_tst_pw_at(zox_tst_pw_x - 2, 3, zox_tst_pw_z - 1, scale));
    if (zox_tst_pp_frame == 1) {
        portal_view_scale = run->scale;
        portal_view_rate = run->rate;
        for (int i = 0; i < 2; i++) {
            if (zox_valid(p[i]) && !run->portals) {
                zox_delete(p[i]);
            }
            if (!zox_valid(p[i]) && run->portals) {
                p[i] = spawn_portal(world, prefab_portal, terrain, i ? zox_tst_pw_at(7, 2, zox_tst_pw_z, scale) : zox_tst_pw_at(zox_tst_pw_x, 2, 3, scale),
                    quaternion_from_normal_up(i ? (float3) { 0, 0, -1 } : (float3) { -1, 0, 0 }, float3_up), portal_cast_size, portal_cast_colors[i], 0);
            }
        }
        if (run->open) {
            portals_link(world, p[0], p[1]);
        }
    } else if (zox_tst_pp_frame == zox_tst_pp_settle) {
        zox_tst_check(zox_tst_pw_views(world) == (run->open ? 2 : 0), "[%s] has [%i] views", run->label, zox_tst_pw_views(world));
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
    zox_tst_check(zox_tst_pp_at == zox_tst_pp_count, "it stopped at run [%i]", zox_tst_pp_at);
    const double none = (zox_tst_pp_ms[0] + zox_tst_pp_ms[zox_tst_pp_count - 1]) / 2;
    for (int i = 0; i < zox_tst_pp_at; i++) {
        zox_log("[tst] [metric] perf_portals [%s]: [%.3fms] a frame, [%+.3fms] over none, the portals' systems [%.3fms], the gpu [%.3fms]",
            zox_tst_pp_runs[i].label, zox_tst_pp_ms[i], zox_tst_pp_ms[i] - none, zox_tst_pp_cpu[i], zox_tst_pp_gpu[i]);
    }
}
