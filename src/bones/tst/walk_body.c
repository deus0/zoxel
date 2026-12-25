// A fixture: bodies of bare bones that walk, no game, realm or terrain, their frames run here, not the engine's
//  - zox_tst_loco_spawn: a body of a kind (zox_tst_loco_kinds) on flat ground (y 0), its owner a place, turn and velocity
//  - zox_tst_loco_begin: kinds spawned and made near bodies (bone_bodies_add), settled
//  - zox_tst_loco_run: one frame of a given length, only the systems that walk a body, in their phases' order (update,
//    physics, follow, locals, bodies, hierarchy). A whole engine's frame is 13ms, this under a tenth of one: a test
//    runs its thousands in one ready, the same every run. Phase order itself is checked by walk_views, in the engine
#define zox_tst_loco_bodies 5
#define zox_tst_loco_no_legs 5     // a kind not in the course (locomotion_shoved.c)
#define zox_tst_loco_legs 4
#define zox_tst_loco_settle 40      // frames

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

static zox_tst_loco_body zox_tst_loco[zox_tst_loco_bodies + 1];
static float zox_tst_loco_raised = 0;       // metres its owner's over its ankles (its box's middle: balance_body.c)

static entity zox_tst_loco_bone(ecs* world, entity skeleton, entity parent, float3 at, float3 parent_at) {
    const float3 place = { at.x, at.y - zox_tst_loco_raised, at.z };
    const float3 local = parent == skeleton ? place : float3_sub(at, parent_at);
    const entity e = spawn_body_bone(world, prefab_bone, skeleton, parent, place, local, float3_single(0.04f));
    zox_setv(e, BoneCentre, place);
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
    zox_add(b->owner, SkeletonOwner);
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

static void zox_tst_loco_run(ecs* world, double dt) {
    const double delta = zox_delta_time;
    zox_delta_time = dt;
    zox_run(world, zox_id(balance_system));
    zox_run(world, zox_id(arm_control_system));
    zox_run(world, zox_id(velocity3_system));
    zox_run(world, zox_id(spine_lean_system));
    zox_run(world, zox_id(head_steady_system));
    zox_run(world, zox_id(feet_plant_system));
    zox_run(world, zox_id(leg_ik_system));
    zox_run(world, zox_id(bone_bodies_system));
    zox_run(world, zox_id(transform3_children_system));
    zox_delta_time = delta;
}

static void zox_tst_loco_begin(ecs* world, const int* kinds, int count, double dt) {
    for (int i = 0; i < count; i++) {
        zox_tst_loco_spawn(world, kinds[i]);
    }
    zox_tst_loco_run(world, dt);    // the bones placed, before they're bodies
    for (int i = 0; i < count; i++) {
        bone_bodies_add(world, zox_tst_loco[kinds[i]].skeleton);
    }
    for (int f = 0; f < zox_tst_loco_settle; f++) {
        zox_tst_loco_run(world, dt);
    }
}

static void zox_tst_loco_end(ecs* world, const int* kinds, int count) {
    for (int i = 0; i < count; i++) {
        zox_delete(zox_tst_loco[kinds[i]].owner);
    }
}
