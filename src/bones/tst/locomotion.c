// manual test: locomotion, bodies walk a course: their feet, legs and lean measured (sys/arm_control.c, ik/sys/feet.c)
//  - bare skeletons on flat ground, no game or realm: a person, one with short legs, one with long, one crouched, one
//    with four legs; near bodies (bone_bodies_add), their owners' velocity and turn set here at a fixed dt as a
//    character's are (a speed eased to), physics moves them: the same every run
//  - the course: standing, walking, slower, running, a stop, turning left and right as it walks, sideways, back the
//    other way, a stop, turning on the spot left and right; once at each of 60, 30, 15 and 12 frames a second
//  - measured from where the bones are in the world: how far the foot it stands on slides, how high a planted foot is
//    off it, the furthest a leg turns in a frame, the lean speeding up and slowing, the feet once it stands
//  - run: bash bsh/tst.sh locomotion
#define zox_tst_loco_bodies 5
#define zox_tst_loco_no_legs 5     // a kind not in the course (locomotion_shoved.c)
#define zox_tst_loco_legs 4
#define zox_tst_loco_rates 4
#define zox_tst_loco_ease 8.0f      // a second, of the way to the speed asked for

typedef struct {
    const char* name;
    float seconds;
    float3 velocity;    // the body's space, +z ahead
    float turn;         // degrees a second about its up
    byte check;         // 1 walking (steps in turn), 2 it ends standing
} zox_tst_loco_part;

static const zox_tst_loco_part zox_tst_loco_course[] = {
    { "stand", 1.0f, { 0, 0, 0 }, 0, 2 },
    { "walk", 2.5f, { 0, 0, 1.3f }, 0, 1 },
    { "slow", 2.0f, { 0, 0, 0.6f }, 0, 1 },
    { "run", 2.0f, { 0, 0, 2.6f }, 0, 0 },
    { "stop", 1.5f, { 0, 0, 0 }, 0, 2 },
    { "left", 2.0f, { 0, 0, 1.2f }, 90, 1 },
    { "right", 2.0f, { 0, 0, 1.2f }, -90, 1 },
    { "sideways", 2.0f, { 1.0f, 0, 0 }, 0, 1 },
    { "back", 2.0f, { 0, 0, -1.0f }, 0, 1 },
    { "ahead", 1.5f, { 0, 0, 1.3f }, 0, 1 },
    { "stop again", 1.5f, { 0, 0, 0 }, 0, 2 },
    { "turn left", 0.5f, { 0, 0, 0 }, 180, 0 },
    { "stand left", 1.2f, { 0, 0, 0 }, 0, 2 },
    { "turn right", 0.5f, { 0, 0, 0 }, -180, 0 },
    { "stand right", 1.2f, { 0, 0, 0 }, 0, 2 },
};
#define zox_tst_loco_parts ((int) (sizeof(zox_tst_loco_course) / sizeof(*zox_tst_loco_course)))

typedef struct { const char* name; float upper; float lower; byte legs; byte crouch; } zox_tst_loco_kind;
static const zox_tst_loco_kind zox_tst_loco_kinds[zox_tst_loco_bodies + 1] = {
    { "person", 0.21f, 0.20f, 2, 0 },
    { "short", 0.11f, 0.11f, 2, 0 },
    { "long", 0.36f, 0.30f, 2, 0 },
    { "crouched", 0.21f, 0.20f, 2, 1 },
    { "four legs", 0.16f, 0.16f, 4, 0 },
    { "no legs", 0.21f, 0.20f, 0, 0 },
};

typedef struct {
    entity owner, skeleton, chest, hips;
    ik_leg legs[zox_tst_loco_legs];
    float3 foot[zox_tst_loco_legs];     // last frame's
    float4 thigh[zox_tst_loco_legs];
    float4 calf[zox_tst_loco_legs];
    byte stepped[zox_tst_loco_legs];
    float3 velocity;
    float yaw;
    float hips_height;
    int last_foot, lowest;
} zox_tst_loco_body;

typedef struct {
    float slid, walked;     // metres the foot it stands on (its lowest) moved, the body went
    float drift;            // the most a planted foot moved in a frame, of its leg
    float off;              // the most a planted foot was off the ground, of its leg
    float turned;           // the fastest a leg's joint turned, degrees a second
    float bobbed;           // the fastest its hips went up or down, metres a second
    float lean_ahead, lean_back;    // degrees
    float under;            // standing, the furthest a foot was from its place, of its leg
    float facing;           // standing, the most a foot was turned from its body, degrees
    float up;               // standing, the lean left, degrees
    int steps, again;       // steps walking, by the foot that stepped before too
    int airborne, frames;   // walking frames no foot was down
} zox_tst_loco_measure;

static zox_tst_loco_body zox_tst_loco[zox_tst_loco_bodies + 1];
static zox_tst_loco_measure zox_tst_loco_measures[zox_tst_loco_rates][zox_tst_loco_bodies];
static float zox_tst_loco_slides[zox_tst_loco_parts];     // the person's slide a part, at 60
static float zox_tst_loco_offs[zox_tst_loco_parts];       // and the most a planted foot was off the ground, metres
static const double zox_tst_loco_dts[zox_tst_loco_rates] = { 1.0 / 60, 1.0 / 30, 1.0 / 15, 1.0 / 12 };
static int zox_tst_loco_rate = 0, zox_tst_loco_at = -1, zox_tst_loco_frame = 0, zox_tst_loco_settling = 0;

static entity zox_tst_loco_bone(ecs* world, entity skeleton, entity parent, float3 at, float3 parent_at) {
    const entity e = spawn_body_bone(world, prefab_bone, skeleton, parent, at, float3_sub(at, parent_at), float3_single(0.04f));
    add_to_BoneLinks(zox_getm(skeleton, BoneLinks), e);
    return e;
}

// its feet's soles at the ground, y 0: its owner stands at its ankles' height
static void zox_tst_loco_spawn(ecs* world, int i) {
    const zox_tst_loco_kind* kind = &zox_tst_loco_kinds[i];
    zox_tst_loco_body* b = &zox_tst_loco[i];
    memset(b, 0, sizeof(*b));
    b->last_foot = b->lowest = -1;
    b->owner = zox_new();
    zox_setv(b->owner, Position3D, ((float3) { i * 4.0f, 0, 0 }));
    zox_setv(b->owner, Rotation3D, quaternion_identity);
    zox_setv(b->owner, Velocity3D, float3_zero);
    const entity skeleton = b->skeleton = spawn_skeleton(world, b->owner);
    const float leg = kind->upper + kind->lower;
    const float3 chest = { 0, leg + 0.2f, 0 }, hips = { 0, leg + 0.06f, 0 }, head = { 0, leg + 0.4f, 0 };
    b->chest = zox_tst_loco_bone(world, skeleton, skeleton, chest, float3_zero);
    b->hips = zox_tst_loco_bone(world, skeleton, b->chest, hips, chest);
    zox_add(b->hips, HipsBone);
    const entity head_bone = zox_tst_loco_bone(world, skeleton, b->chest, head, chest);
    zox_add(head_bone, HeadBone);
    zox_set_link(world, skeleton, HeadBoneLink, head_bone);
    for (int k = 0; k < kind->legs; k++) {
        const float x = k & 1 ? 0.09f : -0.09f;
        const float z = kind->legs > 2 ? (k < 2 ? 0.2f : -0.2f) : 0;
        const float3 thigh = { x, leg, z }, calf = { x, kind->lower, z }, foot = { x, 0, z };
        ik_leg* l = &b->legs[k];
        l->thigh = zox_tst_loco_bone(world, skeleton, b->hips, thigh, hips);
        l->calf = zox_tst_loco_bone(world, skeleton, l->thigh, calf, thigh);
        l->foot = zox_tst_loco_bone(world, skeleton, l->calf, foot, calf);
        // as a generated body's thigh (parts/sys/bones.c)
        zox_add(l->thigh, ThighBone);
        zox_setv(l->thigh, SwingState, 1);
        zox_setv(l->thigh, SwingAngle, 25);
        zox_setv(l->thigh, IKTarget, float3_zero);
        zox_setv(l->thigh, IKWeight, 0);
        zox_setv(l->thigh, FootPlant, float3_zero);
        zox_setv(l->thigh, FootFacing, float3_zero);
        zox_setv(l->thigh, FootStepFrom, float3_zero);
        zox_setv(l->thigh, FootLift, 0);
        zox_setv(l->thigh, FootStep, 0);
    }
    zox_setv(skeleton, CrouchState, kind->crouch);
}

static float zox_tst_loco_angle(float4 a, float4 b) {
    const float4 d = quaternion_rotate(quaternion_inverse(a), b);
    return 2 * acosf(fminf(1, fabsf(d.w))) * radians_to_degrees;
}

// what the last frame made of a body, as it stood at the end of it
static void zox_tst_loco_body_measure(ecs* world, int i, const zox_tst_loco_part* part, byte ending, float dt) {
    zox_tst_loco_body* b = &zox_tst_loco[i];
    zox_tst_loco_measure* m = &zox_tst_loco_measures[zox_tst_loco_rate][i];
    const zox_tst_loco_kind* kind = &zox_tst_loco_kinds[i];
    const float leg = kind->upper + kind->lower;
    const float3 at = zox_getv(b->skeleton, Position3D);
    const float4 turn = zox_getv(b->skeleton, Rotation3D), back = quaternion_inverse(turn);
    int downs = 0, lowest = 0;
    float slid[zox_tst_loco_legs];      // (0 landing: the last of its step isn't stood on)
    for (int k = 0; k < kind->legs; k++) {
        const ik_leg* l = &b->legs[k];
        const float3 foot = zox_getv(l->foot, Position3D);
        const float4 thigh = zox_getv(l->thigh, LocalRotation3D), calf = zox_getv(l->calf, LocalRotation3D);
        const byte stepping = zox_getv(l->thigh, FootStep) > 0;
        const byte planted = !stepping && zox_getv(l->thigh, IKWeight) > 0.99f;
        const float moved = sqrtf(powf(foot.x - b->foot[k].x, 2) + powf(foot.z - b->foot[k].z, 2));
        downs += foot.y < leg * 0.03f;
        slid[k] = b->stepped[k] ? 0 : moved;
        if (!k || foot.y < b->foot[lowest].y) {
            lowest = k;     // (those before it are this frame's)
        }
        if (planted && !b->stepped[k]) {
            m->drift = fmaxf(m->drift, moved / leg);
            m->off = fmaxf(m->off, fabsf(foot.y) / leg);
            if (!i && !zox_tst_loco_rate) {
                zox_tst_loco_offs[zox_tst_loco_at] = fmaxf(zox_tst_loco_offs[zox_tst_loco_at], fabsf(foot.y));
            }
        }
        m->turned = fmaxf(m->turned, fmaxf(zox_tst_loco_angle(b->thigh[k], thigh), zox_tst_loco_angle(b->calf[k], calf)) / dt);
        if (stepping && !b->stepped[k] && part->check == 1) {
            m->steps++;
            m->again += b->last_foot == k;
            b->last_foot = k;
        }
        b->stepped[k] = stepping;
        b->foot[k] = foot;
        b->thigh[k] = thigh;
        b->calf[k] = calf;
        if (ending && part->check == 2) {
            const float3 place = float4_rotate_float3(back, float3_sub(foot, at));
            const float3 rest = zox_getv(l->foot, BonePosition);
            m->under = fmaxf(m->under, sqrtf(powf(place.x - rest.x, 2) + powf(place.z - rest.z, 2)) / leg);
            const float3 toes = float4_rotate_float3(quaternion_rotate(back, zox_getv(l->foot, Rotation3D)), (float3) { 0, 0, 1 });
            m->facing = fmaxf(m->facing, fabsf(atan2f(toes.x, toes.z)) * radians_to_degrees);
        }
    }
    // (running with both off it slides on nothing)
    if (lowest == b->lowest && b->foot[lowest].y < leg * 0.03f) {
        m->slid += slid[lowest];
        if (!i && !zox_tst_loco_rate) {
            zox_tst_loco_slides[zox_tst_loco_at] += slid[lowest];
        }
    }
    b->lowest = lowest;
    if (part->check == 1) {
        m->frames++;
        m->airborne += !downs;
    }
    m->walked += float3_length(b->velocity) * dt;
    const float height = zox_getv(b->hips, Position3D).y;
    m->bobbed = fmaxf(m->bobbed, fabsf(height - b->hips_height) / dt);
    b->hips_height = height;
    const float3 up = float4_rotate_float3(quaternion_rotate(back, zox_getv(b->chest, Rotation3D)), float3_up);
    const float lean = atan2f(up.z, up.y) * radians_to_degrees;
    if (!strcmp(part->name, "walk")) {
        m->lean_ahead = fmaxf(m->lean_ahead, lean);
    } else if (!strcmp(part->name, "stop")) {
        m->lean_back = fminf(m->lean_back, lean);
    }
    if (ending && part->check == 2) {
        m->up = fmaxf(m->up, acosf(fminf(1, up.y)) * radians_to_degrees);
    }
}

static void zox_tst_loco_move(ecs* world, int i, const zox_tst_loco_part* part, float dt) {
    zox_tst_loco_body* b = &zox_tst_loco[i];
    b->yaw += part->turn * degrees_to_radians * dt;
    const float4 rotation = quaternion_from_axis_angle(float3_up, b->yaw);
    // each as fast as its legs are long, crouched slower
    const zox_tst_loco_kind* kind = &zox_tst_loco_kinds[i];
    const float share = sqrtf((kind->upper + kind->lower) / 0.41f) * (kind->crouch ? 0.45f : 1);
    const float3 wanted = float4_rotate_float3(rotation, float3_scale(part->velocity, share));
    b->velocity = float3_add(b->velocity, float3_scale(float3_sub(wanted, b->velocity), 1 - expf(-zox_tst_loco_ease * dt)));
    if (float3_length(b->velocity) < 0.01f) {
        b->velocity = float3_zero;
    }
    const float speed = float3_length(b->velocity);
    zox_setv(b->owner, Rotation3D, rotation);
    zox_setv(b->owner, Velocity3D, b->velocity);
    const byte walking = zox_getv(b->skeleton, WalkState);  // as walk_state_system (controllers3)
    zox_setv(b->skeleton, WalkState, walking ? speed >= 0.15f : speed >= 0.4f);
}

static byte zox_tst_loco_ready(ecs* world) {
    if (zox_tst_loco_rate >= zox_tst_loco_rates) {
        return 1;
    }
    const float dt = (float) zox_tst_loco_dts[zox_tst_loco_rate];
    zox_tst_step(dt);
    zox_tst_waiting = "the course walked";
    if (zox_tst_loco_at < 0) {
        if (!zox_tst_loco_settling) {
            for (int i = 0; i < zox_tst_loco_bodies; i++) {
                zox_tst_loco_spawn(world, i);
            }
        } else if (zox_tst_loco_settling == 2) {
            for (int i = 0; i < zox_tst_loco_bodies; i++) {
                bone_bodies_add(world, zox_tst_loco[i].skeleton);
            }
        } else if (zox_tst_loco_settling > 40 && fabs(zox_delta_time - dt) < 1e-6) {
            zox_tst_loco_at = 0;
            zox_tst_loco_frame = 0;
        }
        zox_tst_loco_settling++;
        return 0;
    }
    const zox_tst_loco_part* part = &zox_tst_loco_course[zox_tst_loco_at];
    const int frames = (int) (part->seconds / dt + 0.5f);
    for (int i = 0; i < zox_tst_loco_bodies; i++) {
        // its first frame's what the settling left: noted, then its measures begun
        zox_tst_loco_body_measure(world, i, part, zox_tst_loco_frame == frames, dt);
        if (!zox_tst_loco_at && zox_tst_loco_frame < 2) {
            memset(&zox_tst_loco_measures[zox_tst_loco_rate][i], 0, sizeof(zox_tst_loco_measure));
        }
        zox_tst_loco_move(world, i, part, dt);
    }
    zox_tst_progress(zox_tst_loco_rate * 100000 + zox_tst_loco_at * 1000 + zox_tst_loco_frame);
    if (++zox_tst_loco_frame > frames) {
        zox_tst_loco_frame = 0;
        if (++zox_tst_loco_at >= zox_tst_loco_parts) {
            for (int i = 0; i < zox_tst_loco_bodies; i++) {
                zox_delete(zox_tst_loco[i].owner);
            }
            zox_tst_loco_at = -1;
            zox_tst_loco_settling = 0;
            zox_tst_loco_rate++;
        }
    }
    return 0;
}

static void zox_tst_loco_check(ecs* world) {
    (void) world;
    for (int i = 0; i < zox_tst_loco_parts; i++) {
        zox_log("[tst] locomotion: person, [%s] its feet slid [%.1f]cm, planted off the ground [%.1f]cm", zox_tst_loco_course[i].name,
            zox_tst_loco_slides[i] * 100, zox_tst_loco_offs[i] * 100);
    }
    for (int r = 0; r < zox_tst_loco_rates; r++) {
        for (int i = 0; i < zox_tst_loco_bodies; i++) {
            const zox_tst_loco_measure* m = &zox_tst_loco_measures[r][i];
            const char* name = zox_tst_loco_kinds[i].name;
            const int fps = (int) (1 / zox_tst_loco_dts[r] + 0.5);
            // under 20 a second a body goes a third of a short leg in a frame: setting off or turned back, a foot left
            //  behind is pulled up a frame, its hips as low as they go (feet_drop_most)
            const byte slow = fps < 20;
            const float drift = slow ? 0.15f : 0.03f, off = slow ? 0.12f : 0.05f;
            zox_log("[tst] [metric] locomotion: %s at %i fps, slid [%.1f]%% of its way, a planted foot moved [%.2f]%% of its leg a frame, off the ground [%.2f]%%, joints [%.0f] degrees a second, hips [%.2f] metres a second up or down",
                name, fps, 100 * m->slid / m->walked, m->drift * 100, m->off * 100, m->turned, m->bobbed);
            zox_log("[tst] [metric] locomotion:    lean ahead [%.1f] back [%.1f], standing: feet [%.1f]%% off their place, turned [%.1f], lean [%.2f]; [%i] steps, [%i] by the same foot, [%i] of [%i] frames no foot down",
                m->lean_ahead, m->lean_back, m->under * 100, m->facing, m->up, m->steps, m->again, m->airborne, m->frames);
            zox_tst_check(m->slid / m->walked < 0.03f, "%s at %i fps, its feet slid [%.1f]%% of its way", name, fps, 100 * m->slid / m->walked);
            zox_tst_check(m->drift < drift, "%s at %i fps, a planted foot moved [%.2f]%% of its leg", name, fps, m->drift * 100);
            zox_tst_check(m->off < off, "%s at %i fps, a planted foot was [%.2f]%% of its leg off the ground", name, fps, m->off * 100);
            zox_tst_check(m->steps > 20 && (zox_tst_loco_kinds[i].legs > 2 || m->again <= m->steps / 10),
                "%s at %i fps, [%i] of [%i] steps by the same foot again", name, fps, m->again, m->steps);
            zox_tst_check(m->airborne <= m->frames / (slow ? 10 : 20), "%s at %i fps, walking [%i] of [%i] frames no foot was down", name, fps,
                m->airborne, m->frames);
            zox_tst_check(m->lean_ahead > 0.5f && m->lean_ahead < 20, "%s at %i fps, speeding up it leant [%.1f]", name, fps, m->lean_ahead);
            zox_tst_check(m->lean_back < -0.5f && m->lean_back > -20, "%s at %i fps, slowing it leant [%.1f]", name, fps, m->lean_back);
            zox_tst_check(m->up < 0.5f, "%s at %i fps, standing it still leans [%.2f]", name, fps, m->up);
            zox_tst_check(m->under < 0.08f, "%s at %i fps, standing its feet are [%.1f]%% of a leg off their place", name, fps, m->under * 100);
            zox_tst_check(m->facing < 15, "%s at %i fps, standing a foot is turned [%.1f] from its body", name, fps, m->facing);
        }
    }
}

void zox_tsts_locomotion(ecs* world) {
    zox_tst_add("locomotion", zox_tst_loco_ready, zox_tst_loco_check, 240);
    zox_tst_set_manual("locomotion");
    zox_tst_set_setup("locomotion", NULL, 1);
}
