// tst: portal_traverse, bodies going through pairs of portals, terrain collisions and physics only
//  - each case its own room (collisions/tst/frame.c's terrain, a chunk 8 metres a side): a floor (its top y 2), walls
//    at x 6 and z 6 and half a metre in on the other sides, a pair of portals 1 wide 2 high on them, or a floor one 1 by 1
//  - walk: pushed into the x wall's, it comes out of the z wall's walking away from it, and never back
//  - fall: dropped into the floor's, it comes out of the z wall's as fast as it fell in
//  - floor: dropped into one floor's, it comes up out of the other clear of the hole, falls back in and comes up where it began
//  - ceiling: walked in at the wall, it drops out of the ceiling; thrown up into the ceiling, out of the wall as fast
//  - endless: the floor's leads to the ceiling's over it, it falls through again and again, faster each time
//  - fast: 60 metres a second at the wall, four times its own size a frame, it goes through too, and back twice off the
//    far walls
//  - blocked: a pillar stands right in front of the way out: the wall stops it
//  - shut: a portal leading nowhere is wall
//  - beside: next to the portal the wall is still wall
//  - dither: pushed just into it and back out, over and over, it's never on neither side
//  - sway: stopped as its eye comes out, its body still in, its head swaying back behind the portal doesn't take it back
//  - run: bash bsh/tst.sh portal_traverse
#define zox_tst_pt_seconds 2.5

typedef struct {
    const char* label;
    float3 position, velocity, force;
    float3 from, from_normal, to, to_normal;    // its portals' places on their surfaces, a zero `to_normal`: shut
    byte room;          // plain, a pillar in front of the way out, or a ceiling (its underside y 7)
    byte through;       // times it should have gone through, by the end
} zox_tst_pt_case;

#define zox_tst_pt_xwall { 6, 3, 2 }, { -1, 0, 0 }
#define zox_tst_pt_zwall { 2, 3, 6 }, { 0, 0, -1 }
enum { zox_tst_pt_plain, zox_tst_pt_pillar, zox_tst_pt_ceiling };
const zox_tst_pt_case zox_tst_pt_cases[] = {
    { "walk", { 4, 2.5f, 2 }, { 0, 0, 0 }, { 12, 0, 0 }, zox_tst_pt_xwall, zox_tst_pt_zwall, 0, 1 },
    { "fall", { 4, 6, 4 }, { 0, 0, 0 }, { 0, 0, 0 }, { 4, 2, 4 }, { 0, 1, 0 }, zox_tst_pt_zwall, 0, 1 },
    { "floor", { 4, 4, 4 }, { 0, 0, 0 }, { 0, 0, 0 }, { 4, 2, 4 }, { 0, 1, 0 }, { 2, 2, 2 }, { 0, 1, 0 }, 0, 2 },
    { "fast", { 1, 2.5f, 2 }, { 60, 0, 0 }, { 0, 0, 0 }, zox_tst_pt_xwall, zox_tst_pt_zwall, 0, 3 },
    { "blocked", { 4, 2.5f, 2 }, { 0, 0, 0 }, { 12, 0, 0 }, zox_tst_pt_xwall, zox_tst_pt_zwall, zox_tst_pt_pillar, 0 },
    { "shut", { 4, 2.5f, 2 }, { 0, 0, 0 }, { 12, 0, 0 }, zox_tst_pt_xwall, { 0, 0, 0 }, { 0, 0, 0 }, 0, 0 },
    { "beside", { 4, 2.5f, 3.1f }, { 0, 0, 0 }, { 12, 0, 0 }, zox_tst_pt_xwall, zox_tst_pt_zwall, 0, 0 },
    { "out of a ceiling", { 4, 2.5f, 2 }, { 0, 0, 0 }, { 12, 0, 0 }, zox_tst_pt_xwall, { 4, 7, 4 }, { 0, -1, 0 }, zox_tst_pt_ceiling, 1 },
    { "into a ceiling", { 4, 4, 4 }, { 0, 9, 0 }, { 0, 0, 0 }, { 4, 7, 4 }, { 0, -1, 0 }, zox_tst_pt_zwall, zox_tst_pt_ceiling, 1 },
    { "endless", { 4, 6, 4 }, { 0, 0, 0 }, { 0, 0, 0 }, { 4, 2, 4 }, { 0, 1, 0 }, { 4, 7, 4 }, { 0, -1, 0 }, zox_tst_pt_ceiling, 6 },
    { "dither", { 5.6f, 2.5f, 2 }, { 0, 0, 0 }, { 0, 0, 0 }, zox_tst_pt_xwall, zox_tst_pt_zwall, 0, 1 },
    { "sway", { 4, 2.5f, 2 }, { 0, 0, 0 }, { 12, 0, 0 }, zox_tst_pt_xwall, zox_tst_pt_zwall, 0, 1 },
};
#define zox_tst_pt_count (sizeof(zox_tst_pt_cases) / sizeof(zox_tst_pt_cases[0]))
#define zox_tst_pt_dither 10
#define zox_tst_pt_sway 11

typedef struct {
    entity e;
    float3 last;
    float3 out, out_velocity;   // the frame it first came out
    float in_speed;
    int through;
    int wall_frames;            // its middle in a wall, not by a portal it's going through
    int split_frames;           // split in two (MeshSplit)
    int split_wrong;            // split with no way in, or whole with one
} zox_tst_pt_body;
zox_tst_pt_body zox_tst_pt_bodies[zox_tst_pt_count];
zox_tst_clock zox_tst_pt_clock;
byte zox_tst_pt_spawned = 0;
entity zox_tst_pt_eye = 0;      // the swaying one's, ahead of its middle

byte zox_tst_pt_solid(const int3 b) {
    return b.y < 4 || b.x >= 12 || b.z >= 12 || b.x < 1 || b.z < 1;
}

byte zox_tst_pt_solid_pillar(const int3 b) {
    return zox_tst_pt_solid(b) || (b.x >= 3 && b.x <= 4 && b.z == 11 && b.y < 9);
}

byte zox_tst_pt_solid_ceiling(const int3 b) {
    return zox_tst_pt_solid(b) || b.y >= 14;
}

static entity zox_tst_pt_portal(ecs* world, entity terrain, float3 at, float3 normal) {
    const byte level = fabsf(normal.y) > 0.5f;
    return spawn_portal(world, prefab_portal, terrain, at, quaternion_from_normal_up(normal, level ? (float3) { 0, 0, 1 } : (float3) { 0, 1, 0 }),
        level ? (float2) { 1, 1 } : (float2) { 1, 2 }, color_white, 0);
}

byte zox_tst_portal_traverse_ready(ecs* world) {
    zox_tst_waiting = "the bodies to go through";
    if (!zox_tst_pt_spawned) {
        if (!zox_tst_clock_prepare(&zox_tst_pt_clock, zox_tst_physics_dt)) {
            return 0;
        }
        zox_tst_pt_spawned = 1;
        for (int i = 0; i < (int) zox_tst_pt_count; i++) {
            const zox_tst_pt_case* c = &zox_tst_pt_cases[i];
            const int3 chunks[] = { { 0, 0, 0 } };
            const entity terrain = zox_tst_tc_spawn_terrain(world, chunks, 1, c->room == zox_tst_pt_pillar ? zox_tst_pt_solid_pillar :
                c->room == zox_tst_pt_ceiling ? zox_tst_pt_solid_ceiling : zox_tst_pt_solid);
            const entity from = zox_tst_pt_portal(world, terrain, c->from, c->from_normal);
            if (float3_length(c->to_normal) > 0) {
                portals_link(world, from, zox_tst_pt_portal(world, terrain, c->to, c->to_normal));
            }
            const zox_tst_tc_body body = { c->label, c->position, c->velocity, c->force.x != 0, { 0 }, { 0.2f, 0.49f, 0.2f } };
            zox_tst_pt_bodies[i] = (zox_tst_pt_body) { .e = zox_tst_tc_spawn_body(world, terrain, &body), .last = c->position };
        }
        const entity swaying = zox_tst_pt_bodies[zox_tst_pt_sway].e;
        zox_tst_pt_eye = zox_new();
        zox_set_parent(world, zox_tst_pt_eye, swaying);
        zox_setv(zox_tst_pt_eye, LocalPosition3D, ((float3) { 0.2f, 0.3f, 0 }));
        zox_setv(zox_tst_pt_eye, LocalRotation3D, quaternion_identity);
        zox_setv(zox_tst_pt_eye, CameraState, zox_camera_state_first_person);
        zox_link(world, swaying, CameraLink, zox_tst_pt_eye);
        return 0;
    }
    zox_tst_clock_tick(&zox_tst_pt_clock);
    for (int i = 0; i < (int) zox_tst_pt_count; i++) {
        const zox_tst_pt_case* c = &zox_tst_pt_cases[i];
        zox_tst_pt_body* b = &zox_tst_pt_bodies[i];
        const float3 p = zox_getv(b->e, Position3D), v = zox_getv(b->e, Velocity3D);
        const byte through = float3_distance(p, b->last) > 1.2f + float3_length(c->velocity) * (float) zox_tst_pt_clock.dt;
        if (through && !b->through++) {
            b->out = p;
            b->out_velocity = v;
        } else if (!b->through) {
            b->in_speed = float3_length(v);
        }
        b->last = p;
        if ((p.x > 6.1f || p.z > 6.1f) && !zox_is_linked_any(world, b->e, PortalExit) && !zox_has(b->e, ColliderHole)) {
            b->wall_frames++;
        }
        b->split_frames += zox_has(b->e, MeshSplit);
        b->split_wrong += zox_has(b->e, MeshSplit) != zox_has(b->e, ColliderHole);
        if (c->force.x != 0 && !b->through) {
            zox_getm(b->e, Acceleration3D)->value.x += c->force.x;
        }
        if (i == zox_tst_pt_sway && b->through) {
            zox_setv(b->e, Velocity3D, float3_zero);
            zox_setv(zox_tst_pt_eye, LocalPosition3D, ((float3) { 0.1f + 0.1f * cosf(zox_tst_pt_clock.frame * 0.1f), 0.3f, 0 }));
        }
        if (i == zox_tst_pt_dither) {
            // held a hair either side of the way in, and out
            const float s = sinf(zox_tst_pt_clock.frame * 0.7f) * 0.02f;
            const float3 at = b->through ? (float3) { 2, 2.49f, 6 - portal_surface_offset + s } : (float3) { 6 - portal_surface_offset - fabsf(s), 2.49f, 2 };
            zox_setv(b->e, Position3D, at);
            zox_setv(b->e, Velocity3D, float3_zero);
            b->last = at;
        }
    }
    return zox_tst_physics_done(zox_tst_pt_clock.time, zox_tst_pt_seconds);
}

void zox_tst_portal_traverse_check(ecs* world) {
    zox_tst_clock_check(&zox_tst_pt_clock, "portals");
    for (int i = 0; i < (int) zox_tst_pt_count; i++) {
        const zox_tst_pt_case* c = &zox_tst_pt_cases[i];
        const zox_tst_pt_body* b = &zox_tst_pt_bodies[i];
        const float3 p = zox_getv(b->e, Position3D);
        zox_log("[tst] [%s] through [%i], out at [%.2f %.2f %.2f] going [%.2f %.2f %.2f] (in at [%.2f] m/s), ended at [%.2f %.2f %.2f]", c->label,
            b->through, b->out.x, b->out.y, b->out.z, b->out_velocity.x, b->out_velocity.y, b->out_velocity.z, b->in_speed, p.x, p.y, p.z);
        zox_tst_check(b->through == c->through, "[%s] went through [%i] times, not [%i]", c->label, b->through, c->through);
        zox_tst_check(!b->split_wrong && !b->split_frames == !b->through, "[%s] was split [%i] frames, [%i] of them wrong", c->label, b->split_frames, b->split_wrong);
        zox_tst_check(!b->wall_frames, "[%s] was in a wall [%i] frames", c->label, b->wall_frames);
        zox_tst_check(p.x < 6 && p.z < 6.05f && p.y > 2.15f, "[%s] ended up in a wall or under the floor", c->label);
        if (!b->through) {
            zox_tst_check(p.x > 5.7f, "[%s] stopped short of the wall", c->label);
        }
    }
    const zox_tst_pt_body* b = zox_tst_pt_bodies;
    zox_tst_check(b[0].out_velocity.z < -0.5f && fabsf(b[0].out_velocity.x) < 0.1f, "walk: it doesn't walk out of the wall");
    zox_tst_check(fabsf(float3_length(b[0].out_velocity) - b[0].in_speed) < 0.5f, "walk: it lost its speed");
    zox_tst_check(b[1].in_speed > 7 && -b[1].out_velocity.z > b[1].in_speed - 0.5f, "fall: its fall didn't become its way out");
    zox_tst_check(b[2].out_velocity.y > b[2].in_speed - 0.5f && float3_distance(b[2].out, (float3) { 2, 2, 2 }) < 0.3f, "floor: it didn't come up out of the floor");
    zox_tst_check(b[3].out_velocity.z < -50, "fast: it lost its speed");
    zox_tst_check(b[7].out_velocity.y < -0.5f && b[7].out.y > 6, "out of a ceiling: it didn't drop out of it");
    zox_tst_check(b[8].in_speed > 3 && -b[8].out_velocity.z > b[8].in_speed - 0.5f, "into a ceiling: its throw didn't become its way out");
    zox_tst_check(zox_getv(b[9].e, Velocity3D).y < -15, "endless: it isn't falling faster and faster, [%.1f]", zox_getv(b[9].e, Velocity3D).y);
}

// tst: portal_gone, the wall is wall again once its portals are destroyed, to a body already leaning into them
//  - run: bash bsh/tst.sh portal_gone
entity zox_tst_pg_body = 0;
entity zox_tst_pg_portals[2];
byte zox_tst_pg_step = 0;
byte zox_tst_pg_had_hole = 0;
zox_tst_clock zox_tst_pg_clock;

byte zox_tst_portal_gone_ready(ecs* world) {
    zox_tst_waiting = "the wall to close";
    if (!zox_tst_pg_body) {
        if (!zox_tst_clock_prepare(&zox_tst_pg_clock, zox_tst_physics_dt)) {
            return 0;
        }
        const int3 chunks[] = { { 0, 0, 0 } };
        const entity terrain = zox_tst_tc_spawn_terrain(world, chunks, 1, zox_tst_pt_solid);
        zox_tst_pg_portals[0] = zox_tst_pt_portal(world, terrain, (float3) { 6, 3, 2 }, (float3) { -1, 0, 0 });
        zox_tst_pg_portals[1] = zox_tst_pt_portal(world, terrain, (float3) { 2, 3, 6 }, (float3) { 0, 0, -1 });
        portals_link(world, zox_tst_pg_portals[0], zox_tst_pg_portals[1]);
        const zox_tst_tc_body body = { "gone", { 5.75f, 2.5f, 2 }, { 0, 0, 0 }, 1, { 0 }, { 0.2f, 0.49f, 0.2f } };
        zox_tst_pg_body = zox_tst_tc_spawn_body(world, terrain, &body);
        return 0;
    }
    zox_tst_clock_tick(&zox_tst_pg_clock);
    if (!zox_tst_pg_step && zox_has(zox_tst_pg_body, ColliderHole)) {
        zox_tst_pg_had_hole = 1;
        zox_tst_pg_step = 1;
        zox_delete(zox_tst_pg_portals[0]);
        zox_delete(zox_tst_pg_portals[1]);
    }
    zox_getm(zox_tst_pg_body, Acceleration3D)->value.x += zox_tst_pg_step ? 12 : 0;
    return zox_tst_physics_done(zox_tst_pg_clock.time, 1);
}

void zox_tst_portal_gone_check(ecs* world) {
    const float3 p = zox_getv(zox_tst_pg_body, Position3D);
    zox_tst_check(zox_tst_pg_had_hole, "it never had a way in, nothing was tested");
    zox_tst_check(!zox_has(zox_tst_pg_body, ColliderHole), "it kept its hole");
    zox_tst_check(!zox_has(zox_tst_pg_body, PortalPoint), "it's still followed");
    zox_tst_check(!zox_has(zox_tst_pg_body, MeshSplit), "it's still split in two");
    zox_tst_check(p.x < 5.85f, "it walked into the wall, to [%.2f]", p.x);
}
