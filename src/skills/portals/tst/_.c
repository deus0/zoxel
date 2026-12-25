// tst: portal_skill, a caster's two portals, shot onto the walls of a room (collisions/tst/frame.c's terrain, a chunk 8
//  metres a side: a floor, its top y 2, a ceiling at 7.5, walls all round, a thin pillar), no game or body; an app for the balls' material
//  - the first ball opens a blue portal, the second a red one, linked; the third moves the blue one
//  - one shot low on a wall is nudged up off the floor; on the pillar there's no room: both stay, that ball is shot again
//  - a ball shot into a portal comes out of the other and opens one where it lands from there
//  - one lands on the ceiling too; a second caster's two are its own: neither moves, takes or links to the other's
//  - each is its caster's size in whole blocks, on their grid; one a block off the floor stands on it; it grows as it opens
//  - a block dug from behind one closes it, and its other is shut; a caster gone, so are theirs, the other's stay open
//  - run: bash bsh/tst.sh portal_skill
typedef struct {
    const char* label;
    float3 aim;
    byte slot;          // whose ball it is
    float3 at;          // where that slot's portal is after, zero for as it was
    float3 normal;
    byte caster;
} zox_tst_psk_shot;
const zox_tst_psk_shot zox_tst_psk_shots[] = {
    { "first", { 6, 4, 3 }, 0, { 6, 4, 3 }, { -1, 0, 0 } },
    { "second", { 3, 4, 6 }, 1, { 3, 4, 6 }, { 0, 0, -1 } },
    { "moved to the floor", { 2, 2, 2 }, 0, { 2, 2, 2 }, { 0, 1, 0 } },
    { "nudged off the floor", { 6, 2.3f, 3 }, 1, { 6, 2.5f, 3 }, { -1, 0, 0 } },
    { "no room", { 4.75f, 4.2f, 4.5f }, 0, { 0, 0, 0 }, { 0, 0, 0 } },
    { "through the floor's", { 2, 2, 2 }, 0, { 0.5f, 0, 0 }, { 1, 0, 0 } },
    { "the ceiling", { 2.9f, 7.5f, 4.4f }, 1, { 3, 7.5f, 4.5f }, { 0, -1, 0 } },
    { "off the grid, a block up", { 0.5f, 3.2f, 1.7f }, 0, { 0.5f, 2.5f, 1.5f }, { 1, 0, 0 } },
    { "another caster's first", { 4, 4, 0.5f }, 0, { 4, 4, 0.5f }, { 0, 0, 1 }, 1 },
    { "another caster's second", { 6, 4, 5 }, 1, { 6, 4, 5 }, { -1, 0, 0 }, 1 },
};
#define zox_tst_psk_count (int) (sizeof(zox_tst_psk_shots) / sizeof(zox_tst_psk_shots[0]))
entity zox_tst_psk_terrain = 0, zox_tst_psk_casters[2], zox_tst_psk_skills[2];
int zox_tst_psk_stage = 0, zox_tst_psk_frames = 0;
double zox_tst_psk_dug = 0;      // when the block was dug
byte zox_tst_psk_ball_seen = 0;
float3 zox_tst_psk_before[2][2];   // each caster's, before the shot

static byte zox_tst_psk_solid(const int3 b) {
    return b.y < 4 || b.y >= 15 || b.x >= 12 || b.z >= 12 || b.x < 1 || b.z < 1 || (b.x == 9 && b.z == 9);
}

static int zox_tst_psk_portals(ecs* world) {
    int count = 0;
    zox_each_begin(Portal);
        count++;
    zox_each_end();
    return count;
}

static entity zox_tst_psk_ball(ecs* world) {
    entity ball = 0;
    zox_each_begin(PortalBall);
        ball = e;
    zox_each_end();
    return ball;
}

static void zox_tst_psk_check_shot(ecs* world, const zox_tst_psk_shot* s) {
    const entity caster = zox_tst_psk_casters[s->caster];
    const entity portals[2] = { portal_cast_of(world, caster, 0), portal_cast_of(world, caster, 1) };
    const entity e = portals[s->slot];
    const byte none = float3_length(s->normal) == 0;
    zox_tst_check(zox_tst_psk_ball_seen, "[%s] no ball was shot", s->label);
    zox_tst_check(zox_valid(e), "[%s] it opened no portal", s->label);
    if (!zox_valid(e)) {
        return;
    }
    for (byte i = 0; i < 2; i++) {
        const entity others = portal_cast_of(world, zox_tst_psk_casters[!s->caster], i);
        zox_tst_check(!zox_valid(others) || float3_distance(zox_getv(others, Position3D), zox_tst_psk_before[!s->caster][i]) < 0.001f,
            "[%s] it moved the other caster's [%i]", s->label, i);
    }
    const quad3 q = portal_quad(world, e);
    const float3 normal = quad3_normal(&q);
    zox_log("[tst] [%s] at [%.2f %.2f %.2f] facing [%.2f %.2f %.2f]", s->label, q.position.x, q.position.y, q.position.z, normal.x, normal.y, normal.z);
    const float3 want = none ? zox_tst_psk_before[s->caster][s->slot] : s->at;
    // one shot through another lands where that sends it: only its wall is known
    const float off = s->at.y || none ? float3_distance(q.position, want) : fabsf(q.position.x - want.x);
    zox_tst_check(off < 0.15f, "[%s] it's [%.2f] from where it should be", s->label, off);
    zox_tst_check(none || float3_dot(normal, s->normal) > 0.99f, "[%s] it doesn't face out of its surface", s->label);
    // a metre of body each way: two blocks
    const float2 size = zox_getv(e, Size2);
    const float3 low = quad3_world(&q, (float3) { -q.half.x, -q.half.y, -portal_surface_offset });
    zox_tst_check(size.x == 1 && size.y == 1, "[%s] it's [%.2f %.2f] big, its caster 1 by 1", s->label, size.x, size.y);
    for (int i = 0; i < 3; i++) {
        const float at = (&low.x)[i] * 2;
        zox_tst_check(fabsf(at - roundf(at)) < 0.01f, "[%s] its corner's off the blocks, [%.2f %.2f %.2f]", s->label, low.x, low.y, low.z);
    }
    zox_tst_check(none || zox_getv(e, PortalOpened) < 0.5f, "[%s] it opened all at once", s->label);
    zox_tst_check(color_equals(zox_getv(e, Color), portal_cast_colors[s->slot]), "[%s] it isn't its colour", s->label);
    zox_tst_check(zox_getv(zox_tst_psk_skills[s->caster], PortalSlot) == (none ? s->slot : !s->slot), "[%s] the next ball isn't the right one", s->label);
    if (zox_valid(portals[!s->slot])) {
        zox_tst_check(zox_get_link(world, e, PortalLink) == portals[!s->slot] && zox_get_link(world, portals[!s->slot], PortalLink) == e,
            "[%s] the two don't lead to each other", s->label);
    }
}

byte zox_tst_portal_skill_ready(ecs* world) {
    zox_tst_progress(++zox_tst_psk_frames);
    const int shot = zox_tst_psk_stage / 3;
    if (!zox_tst_psk_terrain) {
        zox_tst_waiting = "the balls' shader";
        if (!zox_valid(shader_basic3) || !zox_getv(shader_basic3, ShaderGPULink).x) {
            return 0;
        }
        const int3 chunks[] = { { 0, 0, 0 } };
        disable_skill_costs = 1;
        zox_tst_psk_terrain = zox_tst_tc_spawn_terrain(world, chunks, 1, zox_tst_psk_solid);
        for (int i = 0; i < 2; i++) {
            const entity caster = zox_tst_combat_character(world, (float3) { 2.5f, 4, 2.5f }, 10);
            zox_link(world, caster, TerrainLink, zox_tst_psk_terrain);
            zox_setv(caster, RaycastAim, float3_zero);
            zox_tst_psk_skills[i] = spawn_user_skill(world, caster, prefab_skill_portal);
            skill_set_cast(world, zox_tst_psk_skills[i], 0, 0.05f);
            zox_tst_psk_casters[i] = caster;
        }
        return 0;
    }
    if (shot < zox_tst_psk_count) {
        const zox_tst_psk_shot* s = &zox_tst_psk_shots[shot];
        zox_tst_waiting = s->label;
        const byte ball = zox_tst_psk_ball(world) != 0;
        switch (zox_tst_psk_stage % 3) {
            case 0:
                for (byte i = 0; i < 4; i++) {
                    const entity e = portal_cast_of(world, zox_tst_psk_casters[i / 2], i % 2);
                    zox_tst_psk_before[i / 2][i % 2] = zox_valid(e) ? zox_getv(e, Position3D) : float3_zero;
                }
                if (zox_tst_psk_frames < 20) {
                    return 0;   // its cooldown
                }
                zox_setv(zox_tst_psk_casters[s->caster], RaycastAim, s->aim);
                zox_setv(zox_tst_psk_skills[s->caster], ActivateBegin, zox_dirty_trigger);
                zox_tst_psk_ball_seen = 0;
                zox_tst_psk_stage++;
                return 0;
            case 1:
                zox_tst_psk_ball_seen |= ball;
                zox_tst_psk_stage += ball;
                return 0;
            default:
                if (ball) {
                    return 0;
                }
                zox_tst_psk_check_shot(world, s);
                zox_tst_psk_frames = 0;
                zox_tst_psk_stage++;
                return 0;
        }
    }
    const entity first = portal_cast_of(world, zox_tst_psk_casters[0], 0), second = portal_cast_of(world, zox_tst_psk_casters[0], 1);
    switch (zox_tst_psk_stage - zox_tst_psk_count * 3) {
        case 0: {
            zox_tst_check(zox_tst_psk_portals(world) == 4, "two casters have [%i] portals, not 4", zox_tst_psk_portals(world));
            zox_tst_check(zox_valid(second) && zox_has(second, PortalAttached), "a portal isn't attached to its wall");
            // the block behind its middle dug
            const entity chunk = int3_hashmap_get(zox_get(zox_tst_psk_terrain, ChunkLinks)->value, int3_zero);
            set_VoxelNode(zox_getm(chunk, VoxelNode), zox_tst_tc_depth, (byte3) { 5, 15, 8 }, 0);
            // a chunk still to be made has no blocks yet: that says nothing of its wall
            const quad3 on = portal_quad(world, second);
            zox_setv(chunk, ChunkLodDirty, zox_chunk_lod_dirty_start);
            zox_tst_check(portal_surface(world, zox_tst_psk_terrain, &on) == portal_surface_unknown, "a chunk not made yet says its wall's gone");
            zox_remove(chunk, ChunkLodDirty);
            zox_tst_check(portal_surface(world, zox_tst_psk_terrain, &on) == portal_surface_none, "a dug wall is still there");
            zox_tst_psk_dug = zox_current_time;
            zox_tst_psk_frames = 0;
            zox_tst_psk_stage++;
            return 0;
        }
        case 1:
            zox_tst_waiting = "the portal on the dug ceiling to close";
            if (zox_valid(second) && zox_current_time - zox_tst_psk_dug < 5) {
                return 0;
            }
            zox_tst_check(!zox_valid(second), "the portal outlived the block behind it");
            zox_tst_check(zox_valid(first), "its other, on its own wall, closed too");
            zox_tst_check(!zox_valid(first) || !zox_get_link(world, first, PortalLink), "its other still leads there");
            zox_tst_check(zox_tst_psk_portals(world) == 3, "[%i] portals are left, not 3", zox_tst_psk_portals(world));
            zox_delete(zox_tst_psk_casters[0]);
            zox_tst_psk_frames = 0;
            zox_tst_psk_stage++;
            return 0;
        case 2: {
            zox_tst_waiting = "the caster's portals to go";
            if (zox_tst_psk_portals(world) > 2 && zox_tst_psk_frames < 60) {
                return 0;
            }
            const entity a = portal_cast_of(world, zox_tst_psk_casters[1], 0), b = portal_cast_of(world, zox_tst_psk_casters[1], 1);
            zox_tst_check(zox_tst_psk_portals(world) == 2, "a caster gone, [%i] portals are left, not the other's 2", zox_tst_psk_portals(world));
            zox_tst_check(zox_valid(a) && zox_valid(b) && zox_get_link(world, a, PortalLink) == b, "the other caster's pair isn't open any more");
            zox_delete(zox_tst_psk_casters[1]);
            zox_tst_psk_frames = 0;
            zox_tst_psk_stage++;
            return 0;
        }
        default:
            zox_tst_waiting = "the other caster's portals to go";
            return !zox_tst_psk_portals(world) || zox_tst_psk_frames > 60;
    }
}

void zox_tst_portal_skill_check(ecs* world) {
    zox_tst_check(!zox_tst_psk_portals(world), "[%i] portals outlived their caster", zox_tst_psk_portals(world));
}

#include "save.c"

void zox_tsts_portal_skills(ecs* world) {
    (void) world;
    zox_tst_add("portal_save", zox_tst_portal_save_ready, zox_tst_portal_save_check, 20);
    zox_tst_set_setup("portal_save", NULL, 1);
    zox_tst_add("portal_skill", zox_tst_portal_skill_ready, zox_tst_portal_skill_check, 40);
    zox_tst_set_setup("portal_skill", zox_tst_renderer_setup_or(NULL), 1);
    zox_tst_set_app("portal_skill");
}
