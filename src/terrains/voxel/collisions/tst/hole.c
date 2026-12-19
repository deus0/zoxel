// tst: terrain_hole, a body in a hole a block wide and deep, a part of it (a foot) sticking out past its box, walks up
//  to the hole's side, pressed against it a moment, and jumps out (collision_parts), terrain collisions only
//  - its own terrain (frame.c), a chunk (x 0 to 8, z 0 to 8), the floor's top at y 2, a block missing from it for each
//    body (x 4 to 4.5, y 1.5 to 2, z 1 to 1.5, 2.5 to 3 ..)
//  - bodies as big as a character (0.4 x 0.984 x 0.4) dropped into the holes, each a skeleton with one bone at its feet,
//    its part a flat box a little wider than the body (a side's overhang a little different for each, as a generated
//    body's toes stick out of it)
//  - pushed along +x as the player's controls push (a force up to a top speed, Frictioned) at a fixed 60fps; its foot
//    on the hole's side for zox_tst_th_press seconds, it jumps (6 m/s, as a character's jump)
//  - each gets out: past the hole, its feet on the floor; and pressed against the side it never moved back more than a
//    hair a frame (a part touching a block is pushed off it once)
//  - the bug it caught (the character wedged in a one block hole): a part's push out was added once a contact, and a
//    push out can leave it touching the same face, found again: pushed back up to four times its overhang a frame, it
//    was held off the side shaking, its push into it taken away
//  - run: bash bsh/tst.sh terrain_hole
#define zox_tst_th_seconds 3.0
#define zox_tst_th_count 5
#define zox_tst_th_half_y 0.4922f
#define zox_tst_th_press 0.3f
#define zox_tst_th_side 4.5f        // the holes' far side

zox_tst_clock zox_tst_th_clock;
byte zox_tst_th_spawned = 0;
entity zox_tst_th_bodies[zox_tst_th_count];
float zox_tst_th_overhangs[zox_tst_th_count] = { 0.0101f, 0.0117f, 0.0123f, 0.0131f, 0.0149f };
byte zox_tst_th_landed[zox_tst_th_count];
float zox_tst_th_pressed[zox_tst_th_count];     // seconds its foot's been on the side
byte zox_tst_th_jumped[zox_tst_th_count];
float zox_tst_th_back[zox_tst_th_count];        // the most it moved back a frame, pushed into the side, before jumping
float zox_tst_th_last_x[zox_tst_th_count];

static inline float zox_tst_th_hole_z(int i) {
    return 1.25f + 1.5f * i;
}

static inline byte zox_tst_th_is_solid(const int3 block) {
    return block.y < 4 && !(block.x == 8 && block.y == 3 && block.z % 3 == 2 && block.z <= 14);
}

byte zox_tst_terrain_hole_ready(ecs* world) {
    zox_tst_waiting = "the bodies to get out of the holes";
    if (!zox_tst_th_spawned) {
        if (!zox_tst_clock_prepare(&zox_tst_th_clock, zox_tst_physics_dt)) {
            return 0;
        }
        zox_tst_th_spawned = 1;
        const int3 chunks[] = { { 0, 0, 0 } };
        const entity terrain = zox_tst_tc_spawn_terrain(world, chunks, 1, zox_tst_th_is_solid);
        for (int i = 0; i < zox_tst_th_count; i++) {
            const float x = 4.25f - 0.0037f * i;
            const zox_tst_tc_body body = { "hole", { x, 2.0f, zox_tst_th_hole_z(i) }, { 0, 0, 0 }, 1, { 0 },
                { 0.2f, zox_tst_th_half_y, 0.2f } };
            const entity e = zox_tst_tc_spawn_body(world, terrain, &body);
            zox_tst_th_bodies[i] = e;
            zox_tst_th_last_x[i] = x;
            // its foot: a bone at its feet, a flat part wider than it
            const entity skeleton = spawn_skeleton(world, e);
            const float3 feet = { 0, -zox_tst_th_half_y + 0.02f, 0 };
            const float half = 0.2f + zox_tst_th_overhangs[i];
            const entity foot = spawn_body_bone(world, prefab_bone, skeleton, skeleton, feet, feet,
                zox_tst_tc_world_half((float3) { half, 0.01f, half }));
            add_to_BoneLinks(zox_getm(skeleton, BoneLinks), foot);
            zox_setv(foot, BoneCentre, feet);
            zox_setv(foot, Position3D, float3_add(zox_getv(e, Position3D), zox_tst_tc_world(feet)));
        }
        return 0;
    }
    zox_tst_clock_tick(&zox_tst_th_clock);
    const float dt = (float) zox_tst_th_clock.dt;
    for (int i = 0; i < zox_tst_th_count; i++) {
        const entity e = zox_tst_th_bodies[i];
        const float3 p = zox_tst_tc_local(zox_getv(e, Position3D));
        const float3 v = zox_tst_tc_local(zox_getv(e, Velocity3D));
        const float feet = p.y - zox_tst_th_half_y;
        const byte grounded = zox_getv(e, Grounded) == ground_state_grounded;
        if (!zox_tst_th_landed[i]) {
            zox_tst_th_landed[i] = feet < 1.5f + 0.01f && grounded;
        } else if (!zox_tst_th_jumped[i]) {
            if (zox_tst_th_pressed[i] > 0 && zox_tst_th_last_x[i] - p.x > zox_tst_th_back[i]) {
                zox_tst_th_back[i] = zox_tst_th_last_x[i] - p.x;
            }
            if (p.x + 0.2f + zox_tst_th_overhangs[i] >= zox_tst_th_side - 0.005f) {
                zox_tst_th_pressed[i] += dt;
            }
            // pressed against the side a moment: jumps
            if (zox_tst_th_pressed[i] >= zox_tst_th_press && grounded) {
                zox_tst_th_jumped[i] = 1;
                zox_setv(e, Velocity3D, zox_tst_tc_world((float3) { v.x, 6, v.z }));
            }
        }
        zox_tst_th_last_x[i] = p.x;
        if (zox_tst_th_landed[i] && v.x < 1.4f && p.x < 6) {
            Acceleration3D* a = zox_getm(e, Acceleration3D);
            a->value = float3_add(a->value, zox_tst_tc_world((float3) { 19, 0, 0 }));
        }
    }
    return zox_tst_physics_done(zox_tst_th_clock.time, zox_tst_th_seconds);
}

void zox_tst_terrain_hole_check(ecs* world) {
    zox_tst_clock_check(&zox_tst_th_clock, "terrain_hole");
    for (int i = 0; i < zox_tst_th_count; i++) {
        const float3 p = zox_tst_tc_local(zox_getv(zox_tst_th_bodies[i], Position3D));
        const float feet = p.y - zox_tst_th_half_y;
        zox_log("[tst] [metric] terrain_hole [%i] at x [%.3f] feet [%.3f], pressed [%.2fs], moved back up to [%.4f] a frame",
            i, p.x, feet, zox_tst_th_pressed[i], zox_tst_th_back[i]);
        zox_tst_check(zox_tst_float3_finite(p), "[%i] went NaN or infinite", i);
        zox_tst_check(zox_tst_th_landed[i], "[%i] never landed in the hole", i);
        zox_tst_check(zox_tst_th_back[i] < 0.002f,
            "[%i] pressed into the hole's side it moved back [%.4f] in a frame (want under 0.002)", i, zox_tst_th_back[i]);
        zox_tst_check(zox_tst_th_jumped[i], "[%i] its foot was on the hole's side only [%.2fs], never long enough to jump",
            i, zox_tst_th_pressed[i]);
        zox_tst_check(p.x > zox_tst_th_side + 0.2f && fabsf(feet - 2) < 0.02f,
            "[%i] didn't get out of the hole (past x [%.2f], feet at 2): at x [%.3f], feet [%.3f]", i,
            zox_tst_th_side + 0.2f, p.x, feet);
    }
}
