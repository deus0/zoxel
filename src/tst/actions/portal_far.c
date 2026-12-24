// tst: portal_far, a pair twenty chunks apart in a world that loads three round the player: the ground past it comes first
//  - one chunk round the far one (portal_stream_far), the rest once the player's there
//  - nothing's loaded there until the pair is open; the player walks at the near one at once, the wall holds it till then
//  - out of the far one it stands on ground at the height it left
//  - the pair gone, the land it left goes too, the land it's on stays
//  - run: bash bsh/tst.sh portal_far
#define zox_tst_pfar_chunks 20
int zox_tst_pfar_stage = 0, zox_tst_pfar_frames = 0;
double zox_tst_pfar_time = 0;
entity zox_tst_pfar_portals[2];
float3 zox_tst_pfar_home;
byte zox_tst_pfar_wide = 0;     // more came than a portal streams

void zox_tst_portal_far_setup() {
    zox_tst_level_setup();
    terrain_lod_far = 3;
    portal_stream_far = 1;
}

static void zox_tst_pfar_next(void) {
    zox_tst_pfar_stage++;
    zox_tst_pfar_time = zox_current_time;
}

// is the ground under a place there
static byte zox_tst_pfar_ground(ecs* world, entity terrain, float3 at) {
    float3 point, normal;
    return voxel_ground_ray(world, terrain, at, (float3) { at.x, at.y - 3, at.z }, &point, &normal);
}

byte zox_tst_portal_far_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    zox_tst_progress(zox_tst_pfar_stage * 10000 + zox_tst_pfar_frames++);
    const double t = zox_current_time - zox_tst_pfar_time;
    const entity character = zox_tst_player_character(world), terrain = local_terrain;
    const float scale = zox_getv(terrain, BlockScale), high = zox_getv(character, Bounds3D).y;
    const float away = zox_tst_pfar_chunks * octree_size(zox_getv(terrain, NodeDepth)) * scale;
    entity* p = zox_tst_pfar_portals;
    const float3 at = zox_getv(character, Position3D);
    switch (zox_tst_pfar_stage) {
        case 0:
            zox_tst_pw_feet = real_position_to_block_position((float3) { at.x, at.y - high + scale * 0.5f, at.z }, scale);
            zox_tst_pw_build(world, terrain, zox_get_link(world, character, RealmLink));
            zox_tst_pfar_next();
            return 0;
        case 1: {
            zox_tst_waiting = "the wall";
            zox_tst_pfar_home = float3_add(zox_tst_pw_at(9, 0.1f, 2, scale), (float3) { 0, high, 0 });
            zox_setv(character, Position3D, zox_tst_pfar_home);
            zox_setv(character, Velocity3D, float3_zero);
            if (t < 3) {
                return 0;
            }
            const float3 door = zox_tst_pw_at(zox_tst_pw_x, 2.1f, 2, scale), other = { door.x + away, door.y, door.z };
            const float4 facing = quaternion_from_normal_up((float3) { -1, 0, 0 }, float3_up);
            p[0] = spawn_portal(world, prefab_portal, terrain, door, facing, portal_cast_size, portal_cast_colors[0], 0);
            p[1] = spawn_portal(world, prefab_portal, terrain, other, facing, portal_cast_size, portal_cast_colors[1], 0);
            zox_tst_pfar_next();
            return 0;
        }
        case 2:
            zox_tst_waiting = "a pair not open yet";
            if (t < 1) {
                return 0;
            }
            zox_tst_check(!zox_has(p[1], Streamer) && !zox_tst_pfar_ground(world, terrain, zox_getv(p[1], Position3D)), "the land past a shut portal is loaded");
            portals_link(world, p[0], p[1]);
            zox_tst_pfar_next();
            return 0;
        case 3: {
            zox_tst_waiting = "the land past it, and walking through";
            const float3 there = zox_getv(p[1], Position3D);
            const float chunk = away / zox_tst_pfar_chunks;
            const byte ground = zox_tst_pfar_ground(world, terrain, there);
            if (at.x < there.x - away * 0.5f) {
                zox_tst_pfar_wide |= zox_tst_pfar_ground(world, terrain, (float3) { there.x + chunk * 2, there.y, there.z });
            }
            if (at.x > zox_getv(p[0], Position3D).x + 5) {
                const quad3 out = portal_quad(world, p[1]);
                zox_log("[tst] portal_far: through after [%.2fs], [%.0f] metres away", t, at.x - zox_tst_pfar_home.x);
                zox_tst_check(ground, "it went through before the land there was loaded");
                zox_tst_check(quad3_distance(&out, at) < 1.5f, "it came out [%.2f] from the far one", quad3_distance(&out, at));
                zox_tst_pfar_next();
                return 0;
            }
            zox_setv(character, Velocity3D, ((float3) { 2, zox_getv(character, Velocity3D).y, 0 }));
            if (t > 20) {
                zox_tst_check(0, "it didn't go through, the land there is loaded [%i], it's at [%.2f %.2f %.2f]", ground, at.x, at.y, at.z);
                return 1;
            }
            return 0;
        }
        case 4: {
            zox_tst_waiting = "standing there, the rest of the land to come";
            const byte rest = zox_tst_pfar_ground(world, terrain, (float3) { at.x + away / zox_tst_pfar_chunks * 2, at.y, at.z });
            if (t < 2 || (!rest && t < 20)) {
                return 0;
            }
            zox_tst_check(!zox_tst_pfar_wide, "more than a chunk round the far portal was loaded for it");
            zox_tst_check(rest, "the player there, only the portal's land is loaded");
            zox_tst_check(zox_getv(character, Grounded) == ground_state_grounded, "it isn't standing on the ground there");
            zox_tst_check(fabsf(at.y - zox_tst_pfar_home.y) < 0.5f, "it's [%.2f] off the height it left", at.y - zox_tst_pfar_home.y);
            zox_tst_check(zox_tst_pfar_ground(world, terrain, zox_tst_pfar_home), "the land it left is gone, its way back open");
            zox_delete(p[0]);
            zox_delete(p[1]);
            // a chunk on: what no one's by goes as someone moves
            zox_setv(character, Position3D, ((float3) { at.x - away / zox_tst_pfar_chunks, at.y + 0.1f, at.z }));
            zox_tst_pfar_next();
            return 0;
        }
        case 5: {
            zox_tst_waiting = "the land it left to go";
            const byte home = zox_tst_pfar_ground(world, terrain, zox_tst_pfar_home);
            if (home && t < 15) {
                return 0;
            }
            zox_tst_check(!home, "the pair gone, the land it left is still loaded");
            zox_tst_check(zox_tst_pfar_ground(world, terrain, at), "the land it's on is gone");
            zox_tst_pfar_next();
            return 1;
        }
    }
    return 1;
}

void zox_tst_portal_far_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_pfar_stage == 6, "it stopped at stage [%i]", zox_tst_pfar_stage);
}
