// portal_stream: a camera by one portal of a pair makes the other a streamer, so the ground past it is there first
//  - not the one it's by, nor for one that loads nothing itself (a portal's view) or is in another world
//  - nor either of a pair standing where the camera's own ground is whole already
//  - it stays one a little further off than it became one (portal_stream_distance), then stops; a shut one does too
typedef struct {
    const char* label;
    float x;            // the camera's place, the pair is at 0 and 1000
    byte loads;         // is it a streamer
    byte here, there;   // are the two after
} zox_tst_portal_stream_step;
const zox_tst_portal_stream_step zox_tst_portal_stream_steps[] = {
    { "between them", 500, 1, 0, 0 },
    { "by the first", 5, 1, 0, 1 },
    { "a little further", portal_stream_distance * 1.1f, 1, 0, 1 },
    { "far from it", portal_stream_distance * 1.5f, 1, 0, 0 },
    { "a little nearer", portal_stream_distance * 1.1f, 1, 0, 0 },
    { "by the second", 995, 1, 1, 0 },
    { "loading nothing", 995, 0, 0, 0 },
    { "back by it", 995, 1, 1, 0 },
};
#define zox_tst_portal_stream_count (int) (sizeof(zox_tst_portal_stream_steps) / sizeof(zox_tst_portal_stream_steps[0]))
entity zox_tst_portal_stream_near[2];     // a pair by the camera's first place
entity zox_tst_portal_stream_ends[2], zox_tst_portal_stream_camera = 0;
int zox_tst_portal_stream_frame = 0;

byte zox_tst_portal_stream_ready(ecs* world) {
    entity* p = zox_tst_portal_stream_ends;
    const int frame = zox_tst_portal_stream_frame++, step = frame / 4;
    if (!frame) {
        const entity terrain = zox_new();
        zox_setv(terrain, NodeDepth, 4);
        zox_setv(terrain, BlockScale, 0.5f);
        terrain_lod_near = 3;       // whole for 16 metres round it
        for (int i = 0; i < 2; i++) {
            p[i] = spawn_portal(world, prefab_portal, terrain, (float3) { i * 1000, 0, 0 }, quaternion_identity, (float2) { 1, 2 }, color_white, 0);
        }
        portals_link(world, p[0], p[1]);
        for (int i = 0; i < 2; i++) {
            zox_tst_portal_stream_near[i] = spawn_portal(world, prefab_portal, terrain, (float3) { 2 + i * 8, 0, 0 }, quaternion_identity, (float2) { 1, 2 }, color_white, 0);
        }
        portals_link(world, zox_tst_portal_stream_near[0], zox_tst_portal_stream_near[1]);
        const entity e = zox_new();
        zox_add(e, Camera3);
        zox_link(world, e, StreamLink, terrain);
        zox_tst_portal_stream_camera = e;
    }
    if (step >= zox_tst_portal_stream_count) {
        if (frame == zox_tst_portal_stream_count * 4) {
            portals_unlink(world, p[0]);
        }
        return frame > zox_tst_portal_stream_count * 4 + 4;
    }
    const zox_tst_portal_stream_step* s = &zox_tst_portal_stream_steps[step];
    if (frame % 4 == 0) {
        zox_setv(zox_tst_portal_stream_camera, Position3D, ((float3) { s->x, 0, 0 }));
        if (s->loads) {
            zox_add(zox_tst_portal_stream_camera, Streamer);
        } else {
            zox_remove(zox_tst_portal_stream_camera, Streamer);
        }
    } else if (frame % 4 == 3) {
        zox_tst_check(zox_has(p[0], Streamer) == s->here && zox_has(p[1], Streamer) == s->there, "[%s] the first streams [%i], the second [%i]",
            s->label, zox_has(p[0], Streamer), zox_has(p[1], Streamer));
        if (s->x < 10) {
            zox_tst_check(!zox_has(zox_tst_portal_stream_near[0], Streamer) && !zox_has(zox_tst_portal_stream_near[1], Streamer), "[%s] a pair by the camera loads what's there", s->label);
        }
        zox_tst_check(!s->there || zox_get_link(world, p[1], StreamLink) == zox_get_link(world, p[1], TerrainLink), "[%s] it streams another terrain", s->label);
    }
    return 0;
}

void zox_tst_portal_stream_check(ecs* world) {
    zox_tst_check(!zox_has(zox_tst_portal_stream_ends[0], Streamer), "a shut portal still streams");
}
