// tst: portal_dispose, what portals had on the gpu goes with them, whichever way they end
//  - a pair before a camera, a view drawn past each: more textures, frame and render buffers than before
//  - its portals destroyed, their terrain gone (a realm unloaded), their camera gone, the pair shut or See Through Portals
//    off (views go after portal_view_keep): no view is left, and none of what they had
//  - run: bash bsh/tst.sh portal_dispose --module portals (--vulkan): in the whole game the menu fades over its pictures
enum { zox_tst_pds_portals, zox_tst_pds_terrain, zox_tst_pds_camera, zox_tst_pds_shut, zox_tst_pds_setting, zox_tst_pds_ways };
static const char* zox_tst_pds_labels[zox_tst_pds_ways] = { "destroyed", "terrain gone", "camera gone", "shut", "setting off" };
typedef struct { int textures, fbos, rbos, buffers; } zox_tst_pds_counts;
#define zox_tst_pds_rounds (zox_tst_pds_ways * 2)     // the first of each warms up
int zox_tst_pds_round = 0, zox_tst_pds_stage = 0, zox_tst_pds_frames = 0;
entity zox_tst_pds_terrain_e = 0, zox_tst_pds_camera_e = 0, zox_tst_pds_ends[2];
zox_tst_pds_counts zox_tst_pds_before;

static zox_tst_pds_counts zox_tst_pds_count(void) {
    return (zox_tst_pds_counts) { zox_gpu_textures_live, zox_gpu_fbos_live, zox_gpu_rbos_live, zox_gpu_buffers_live };
}

static void zox_tst_pds_next(void) {
    zox_tst_pds_stage++;
    zox_tst_pds_frames = 0;
}

// the views last wanted longer ago than they are kept: a shut pair's wait isn't sat out
static void zox_tst_pds_age(ecs* world) {
    zox_each_begin(PortalSeen);
        zox_setv(e, PortalSeen, zox_current_time - portal_view_keep - 1);
    zox_each_end();
}

byte zox_tst_portal_dispose_ready(ecs* world) {
    const int way = zox_tst_pds_round % zox_tst_pds_ways;
    entity* p = zox_tst_pds_ends;
    zox_tst_progress(++zox_tst_pds_frames + zox_tst_pds_round * 100000 + zox_tst_pds_stage * 10000);
    switch (zox_tst_pds_stage) {
        case 0:
            zox_tst_waiting = "the app and its shaders";
            if (!zox_valid(main_app) || !zox_has(main_app, ShadersReady) || !zox_getv(zox_get_link(world, prefab_portal, MaterialLink), MaterialGPULink) ||
                zox_tst_pds_frames < 20) {
                return 0;
            }
            apply_post_processing_setting(world, main_app, 0);
            zox_tst_pds_before = zox_tst_pds_count();
            zox_tst_pds_terrain_e = zox_new();
            const float3 eye = { 0.5f, 1000, 3 };
            zox_tst_pds_camera_e = spawn_viewport_camera(world, main_app, eye, camera_look_at(eye, (float3) { 0.5f, 1000, 0 }), 60, viewport_grid_cell(0, 1, 1));
            for (int i = 0; i < 2; i++) {
                p[i] = spawn_portal(world, prefab_portal, zox_tst_pds_terrain_e, (float3) { i * 1.2f, 1000, 0 }, quaternion_identity, (float2) { 1, 2 }, color_white, 0);
            }
            portals_link(world, p[0], p[1]);
            zox_tst_pds_next();
            return 0;
        case 1: {
            zox_tst_waiting = "a view drawn past each";
            const entity a = portal_view_of(world, p[0], zox_tst_pds_camera_e), b = portal_view_of(world, p[1], zox_tst_pds_camera_e);
            if (!a || !b || !zox_get(a, PortalPicture)->drawn || !zox_get(b, PortalPicture)->drawn) {
                return 0;
            }
            const zox_tst_pds_counts now = zox_tst_pds_count(), before = zox_tst_pds_before;
            zox_tst_check(now.textures >= before.textures + 2 && now.fbos >= before.fbos + 2 && now.rbos >= before.rbos + 2,
                "[%s] two views have [%i] textures, [%i] frame and [%i] render buffers: nothing to give back", zox_tst_pds_labels[way],
                now.textures - before.textures, now.fbos - before.fbos, now.rbos - before.rbos);
            if (way == zox_tst_pds_portals) {
                zox_delete(p[0]);
                zox_delete(p[1]);
            } else if (way == zox_tst_pds_terrain) {
                zox_delete(zox_tst_pds_terrain_e);
            } else if (way == zox_tst_pds_camera) {
                zox_delete(zox_tst_pds_camera_e);
            } else if (way == zox_tst_pds_setting) {
                zox_tst_check(set_app_setting_byte(world, main_app, "See Through Portals", 0), "no See Through Portals setting");
                zox_tst_pds_age(world);
            } else {
                portals_unlink(world, p[0]);
                zox_tst_pds_age(world);
            }
            zox_tst_pds_next();
            return 0;
        }
        case 2:
            zox_tst_waiting = "their views to go";
            if (zox_tst_pv_views(world)) {
                for (int i = 0; i < 2 && way >= zox_tst_pds_shut; i++) {
                    const entity view = portal_view_of(world, p[i], zox_tst_pds_camera_e);
                    if (view) {
                        zox_setv(view, PortalSeen, zox_current_time - portal_view_keep - 1);    // unwanted long enough
                    }
                }
                return 0;
            }
            if (way == zox_tst_pds_setting) {
                set_app_setting_byte(world, main_app, "See Through Portals", 1);    // the next round's views need it back
            }
            // the rest of the round
            const entity rest[] = { p[0], p[1], zox_tst_pds_terrain_e, zox_tst_pds_camera_e };
            for (int i = 0; i < 4; i++) {
                if (zox_valid(rest[i])) {
                    zox_delete(rest[i]);
                }
            }
            zox_tst_pds_next();
            return 0;
        default: {
            zox_tst_waiting = "what they had to go";
            if (zox_tst_pds_frames < 20) {
                return 0;
            }
            const zox_tst_pds_counts now = zox_tst_pds_count(), before = zox_tst_pds_before;
            zox_log("[tst] [%s] left textures [%+i] frame buffers [%+i] render buffers [%+i] buffers [%+i]", zox_tst_pds_labels[way],
                now.textures - before.textures, now.fbos - before.fbos, now.rbos - before.rbos, now.buffers - before.buffers);
            if (zox_tst_pds_round >= zox_tst_pds_ways) {
                zox_tst_check(now.textures == before.textures, "[%s] left [%i] textures", zox_tst_pds_labels[way], now.textures - before.textures);
                zox_tst_check(now.fbos == before.fbos, "[%s] left [%i] frame buffers", zox_tst_pds_labels[way], now.fbos - before.fbos);
                zox_tst_check(now.rbos == before.rbos, "[%s] left [%i] render buffers", zox_tst_pds_labels[way], now.rbos - before.rbos);
                zox_tst_check(now.buffers <= before.buffers, "[%s] left [%i] buffers", zox_tst_pds_labels[way], now.buffers - before.buffers);
            }
            zox_tst_pds_stage = zox_tst_pds_frames = 0;
            return ++zox_tst_pds_round >= zox_tst_pds_rounds;
        }
    }
}

void zox_tst_portal_dispose_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_pds_round == zox_tst_pds_rounds, "it stopped at round [%i]", zox_tst_pds_round);
}
