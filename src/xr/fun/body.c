// XR in a game: the player's character is the body, the headset's pose on top of it
//  - in a game the xr camera is on the character's head bone (the first person attach, controllers3
//    head_camera.c): the sticks move and turn the character (as a gamepad's), so the roam doesn't fly it, and
//    never takes the camera up (the hierarchy writes it each frame: the roam took it up every frame, folding the
//    head's turn into the body's, the body fought the head)
//  - the eyes: the character's facing (its +z the tracking space's -z), at its neck (the head bone's pivot), the
//    head's turn swinging the eyes about it (the camera's offset from the head), the headset's pose on top
//  - walking in the real room (the head's tracked x z) moves the character by the move, as the stick's view does:
//    each frame's step (the hips past the real neck's reach, xr_room_walk_system) is added to the view's lead on the
//    body (xr_stick_lead), the move pushes the body after it (forces, never its velocity: doc/modules/physics.md), walls
//    stop it, the lead's at most xr_stick_lead_max and never into a block
//  - the head bone turns as the headset does (xr_head_bone_system), the voxel head matches and the camera on it
//    (raycasts) looks where the head looks; its breathing bob is taken off (bobbing eyes sicken)
//  - the spine follows the real neck (xr_spine_solve): the chest's line, hips to neck, turned at the neck
//    (SpineLean, bones/ik sys/spine.c), the hips shifted (HipsShift): a neck closer to the hips than the line is long
//    bends, the hips back and the chest pitched down (to xr_bend_angle_max), then the rest crouches, the hips down
//    (the knees bend); one farther leans the line its way (to xr_lean_angle_max), what the spine can't reach across
//    the ground the hips take (HipsShift); the feet planted (PlantFeet, sys/feet.c) under all of it, the body still:
//    leaning in place never moves it (it crept after a neck 2cm past the spine's reach, a foot at a time); the neck
//    past xr_lean_step_reach across the ground is a step: the hips under it again, the body moved there, both feet
//    stepping after; it leaned only by the neck's x z (bending down read as leaning forward, the body walked
//    forward, the drop crouched it), before that it slid the whole upright body (the eyes sank into the chest)
//  - the view rides the real neck: what the body can't reach (xr_body_view_off) moves the head and eyes the rest
//  - the eyes inside a solid block close the lids (xr_wall_lids, eye_render.c), open out of it: the body not pushed
//  - the view is the head's (doc/design/vr.md): its facing (xr_view_rotation) is level and turned only by the player
//    (the right stick, the headset), its place moved only by the player (the stick, the room) and the body's standing
//    place: never turned or tipped by the body's physics; the body keeps up, steered by torque (FaceDirection), so a
//    knock turns or tips it and it recovers; while it's down (not upright) the stick waits and the view holds its height
//  - turning round: the body's heading (xr_body_heading) turns after the head, easing from xr_body_follow_start off it,
//    at once past xr_body_follow_angle (xr_body_follow), the body steering after it; the feet step round
//  - recentred (a headset's system button, xr_recentred): the body's heading to the view's straight ahead, the view
//    still
//  - walking by the stick the walk's swing has the legs
//  - the real neck (xr_neck_room): the headset is the eyes, which swing about the player's neck as they look about
//    (down: forward and lower); the body's head bone swings the eyes about the character's neck already, so only
//    the neck's moves count (looking down slid the body forward, dropped the eyes into the chest)
//  - xr_head_now_*: the head's latest tracked pose, written by a headset (openxr/render.c) or the simulator (sim/)
float4 xr_head_now_rotation = { 0, 0, 0, 1 };
float3 xr_head_now_position = { 0, 0, 0 };
static float3 xr_body_hips_room;        // the body's hips in the room (x z, tracked, unscaled): the neck leans off them
static byte xr_body_room_started = 0;
float3 xr_body_view_off = { 0, 0, 0 };  // the real neck past where the body's reaches (the body's space, scaled)
#define xr_lean_angle_max 0.9f          // radians, the upper body leaning (the neck farther than the spine is long)
#define xr_bend_angle_max 1.9f          // radians, the upper body bending down (the neck closer)
#define xr_bend_back_max 0.45f          // of the spine's length, the hips back bending
#define xr_crouch_max 0.45f             // of the leg's length, the hips' drop crouching
// looking down (the head pitched below the horizon, the neck still): the upper body pitched forward from the hips,
//  the hips back, out from under the eyes (the voxel chest's deeper than a person's: the eyes swung down into it)
//  - a little: the head turns at its neck (its joint), the eyes swing ahead of the chest by themselves; pitched far
//    (0.95) the body's neck sank 9.5cm under the eyes (they stay the player's) and the head rose round them
#define xr_look_bend_start 0.35f        // radians below the horizon before it bends
#define xr_look_bend_rate 1.2f          // the upper body's pitch per radian past it
#define xr_look_bend_max 0.3f           // radians, the most it pitches looking down
#define xr_lean_step_reach 0.8f         // of the spine's line, the real neck across the ground off the hips before
                                        //  the body steps under it (leaning in place: the spine, then the hips)
#define xr_body_view_off_max 0.1f       // the body's space, the most the view leaves the body's neck

// the stick's view (doc/features/vr.md): the view moves at the stick's speed at once (xr_stick_velocity, movement.c), the
//  body walks after it by the move (physics: speeding up, sliding, collisions); the view's lead on the body
//  (xr_stick_lead) is the stick's move less the body's, the body pushed toward it (movement.c player3_move_xr)
//  - counted after physics: where the eyes are drawn (xr_body_frame_get) the lead's this frame's, so the view moves
//    exactly the stick's speed; carried over at the next frame's start (xr_room_walk_system)
//  - the room's steps (xr_room_walk_system) add to it: the body walks after the real neck as after the stick's view
//  - at most xr_stick_lead_max: a body stopped by a wall stops the view that far on (inside the body's own width)
#define xr_stick_lead_max 0.25f
#define xr_stick_lead_clear 0.06f   // the near plane: the view's eyes kept this far from
                                    //  a solid block along its lead (a stopped body's lead took the eyes 21cm into a
                                    //  wall, tst xr_stick)
static float3 xr_stick_body_from;       // the body's place at this frame's start
static entity xr_stick_body = 0;        // the body it was: another (a respawn's) is placed, no lead
static float3 xr_stick_frame_velocity;  // this frame's stick velocity and dt (they're the next frame's by the eyes' draw)
float xr_stick_frame_dt = 0;            // the game tests measure the view's speed by it (tst xr_stick_world)
byte xr_stick_started = 0;

static inline entity xr_body_head(ecs* world, entity camera);     // below: the camera's head bone
static inline byte xr_body_is_upright(ecs* world, entity character);    // below: not knocked down
static float3 xr_body_eyes_unled(ecs* world, entity camera, entity head, entity character, float4 head_rotation);

// is a place in a solid block to a body: one in its way through a wall (ColliderHole, by a portal) is open, as to its
//  collisions
static byte xr_body_in_wall(ecs* world, entity character, entity terrain, float3 point) {
    const float scale = zox_getv(terrain, BlockScale);
    const int3 block = real_position_to_block_position(point, scale);
    if (zox_has(character, ColliderHole)) {
        const float3 middle = { (block.x + 0.5f) * scale, (block.y + 0.5f) * scale, (block.z + 0.5f) * scale };
        if (obb_contains(&zox_get(character, ColliderHole)->value, middle)) {
            return 0;
        }
    }
    return block_is_solid_at(world, terrain, zox_get_link(world, terrain, RealmLink), block);
}

// of the stick's move (0 to 1) a lead can take: up to xr_stick_lead_max from the body (a body stopped by a wall stops the
//  view that far on), a lead already past it (the body knocked away) only coming back
static inline float xr_stick_lead_room(float3 base, float3 stick) {
    const float a = float3_dot(stick, stick);
    const float b = float3_dot(base, stick);
    const float c = float3_dot(base, base) - xr_stick_lead_max * xr_stick_lead_max;
    if (a <= 0 || float3_dot(float3_add(base, stick), float3_add(base, stick)) <= xr_stick_lead_max * xr_stick_lead_max) {
        return 1;
    }
    if (c >= 0) {
        return 0;
    }
    return clampf((-b + sqrtf(b * b - a * c)) / a, 0, 1);
}

// the lead now: the last frame's less the body's move since (bar its room step), the view staying where it was, and
//  the stick's move this frame as far as it may go: never into a solid block (the eyes' place led, the camera on the head
//  ~12cm ahead of the head bone, and a little past it its way, in the air), none while the body's down
//  - water and grass aren't solid (their BlockCollider air): any voxel held the view still in a lake, the body pulled
//    back under it, it couldn't walk or swim (play test)
static inline float3 xr_stick_lead_now(ecs* world, entity character) {
    if (!xr_stick_started) {
        return float3_zero;
    }
    const float3 now = zox_getv(character, Position3D);
    float3 base = character != xr_stick_body ? float3_zero : float3_sub(xr_stick_lead, float3_sub(now, xr_stick_body_from));
    base.y = 0;
    float3 stick = float3_scale(xr_stick_frame_velocity, xr_stick_frame_dt);
    stick.y = 0;
    float t = xr_body_is_upright(world, character) ? xr_stick_lead_room(base, stick) : 0;
    const entity terrain = zox_get_link(world, character, TerrainLink);
    const entity head = xr_body_head(world, xr_camera);
    if (t > 0 && zox_valid(terrain) && zox_has(terrain, BlockScale) && zox_valid(head)) {
        const float3 head_now = xr_body_eyes_unled(world, xr_camera, head, character, xr_head_now_rotation);
        // the led eyes, and their near plane the stick's way (the lead can be sideways, a body slid along a wall)
        const float3 ahead = float3_scale(stick, xr_stick_lead_clear / float_max(float3_length(stick), 0.0001f));
        for (; t > 0; t = float_max(0, t - 0.1f)) {
            const float3 led = float3_add(head_now, float3_add(base, float3_scale(stick, t)));
            if (!xr_body_in_wall(world, character, terrain, led) && !xr_body_in_wall(world, character, terrain, float3_add(led, ahead))) {
                break;
            }
        }
    }
    return float3_add(base, float3_scale(stick, t));
}

// the eyes from the neck's pivot, in the head's space (-z ahead): up and forward of it
#define xr_neck_to_eyes ((float3) { 0, 0.10f, -0.08f })

// the player's neck in the room, from the head's tracked pose, from where it is with the head level at the origin
//  (OpenXR's local space starts there): still as the head turns about it
static inline float3 xr_neck_room(float4 head_rotation, float3 head_position) {
    return float3_add(float3_sub(head_position, float4_rotate_float3(head_rotation, xr_neck_to_eyes)), xr_neck_to_eyes);
}

static inline float4 xr_body_turn_around() {
    return quaternion_from_euler((float3) { 0, M_PI, 0 });
}

static inline entity xr_body_character(ecs* world) {
    const entity player = zox_players[0];
    return zox_valid(player) ? zox_get_link(world, player, CharacterLink) : 0;
}

// the bone the camera rides on (its head, the chest without one: camera_view_bone), 0 when it's not on one (menus:
//  the roam flies)
static inline entity xr_body_head(ecs* world, entity camera) {
    const entity parent = zox_valid(camera) ? zox_get_parent(world, camera) : 0;
    return zox_valid(parent) && zox_has(parent, Bone) ? parent : 0;
}

// the view's facing in the world (the tracking space's: the headset's -z its ahead), level: turned only by the player
float4 xr_view_rotation = { 0, 0, 0, 1 };
float3 xr_body_heading = { 0, 0, 1 };   // the way the body's steered to face (world, flat), after the head
static float3 xr_body_stand;            // where the body last stood upright (the view holds its height while it's down)
// its body down (dead, playing dead: doc/design/skills.md), the player walks off it in the room as its ghost (its body
//  shown: xr_ghost_body_place): the view carried by the room's walk (flat, world), up to xr_ghost_leash from it; up
//  again, the view's back in it
static float3 xr_ghost_off;
#define xr_ghost_leash 2.0f             // metres (scaled)
entity xr_ghost_body = 0;               // its ghost's body (the realm's ghost kind: npcs/fun/ghost.c) while it's down
#define xr_body_follow_angle 0.9f       // radians the head turns off the body: past it the body turns at once
#define xr_body_follow_start 0.35f      // radians the head turns off the body before the body eases after it
#define xr_body_follow_rate 4.0f        // per second, the body easing after the head
#define xr_body_upright 0.9f            // the body's up along its gravity's up: under it, it's down

// the body's rotation with its tilt off: its heading stood on its gravity's up
static inline float4 xr_body_level(ecs* world, entity character) {
    const float4 rotation = zox_getv(character, Rotation3D);
    const float3 up = character_up(world, character);
    const float3 body_up = float4_rotate_float3(rotation, float3_up);
    if (float3_dot(body_up, up) < -0.999f) {
        return quaternion_rotate(quaternion_from_axis_angle(float4_rotate_float3(rotation, (float3) { 0, 0, 1 }), (float) M_PI), rotation);
    }
    return float4_normalize(quaternion_rotate(quaternion_from_to(body_up, up), rotation));
}

static inline byte xr_body_is_upright(ecs* world, entity character) {
    return float3_dot(float4_rotate_float3(zox_getv(character, Rotation3D), float3_up), character_up(world, character)) > xr_body_upright;
}

// the view's facing (the tracking space's in the world): its own once started, before that the body's level one
static inline float4 xr_body_rotation(ecs* world, entity character) {
    return xr_stick_started ? xr_view_rotation : quaternion_rotate(xr_body_level(world, character), xr_body_turn_around());
}

// the room into the body's (the skeleton's) space: the view's facing on the body's, as it's turned and tipped now
static inline float4 xr_body_room_to_body(ecs* world, entity character) {
    return quaternion_rotate(quaternion_inverse(zox_getv(character, Rotation3D)), xr_body_rotation(world, character));
}

// the head bone's turn on the body: the headset's, from the room into the body, turned back to the bone's +z
static inline float4 xr_body_head_local(ecs* world, entity character, float4 head_rotation) {
    return quaternion_rotate(quaternion_rotate(xr_body_room_to_body(world, character), head_rotation), xr_body_turn_around());
}

// the eyes from the neck, world, for the view's facing: the camera's offset from the head bone (its space), turned
//  by the head's tracked turn on the view
static inline float3 xr_body_eyes(ecs* world, entity camera, entity head, float4 rotation, float4 head_rotation) {
    const float3 offset = float4_rotate_float3(quaternion_inverse(zox_getv(head, Rotation3D)),
        float3_sub(zox_getv(camera, Position3D), zox_getv(head, Position3D)));
    return float4_rotate_float3(quaternion_rotate(rotation, head_rotation), float4_rotate_float3(xr_body_turn_around(), offset));
}

// the body's heading eases after the head (the player turning round in the room): from xr_body_follow_start off it,
//  at once past xr_body_follow_angle; the body steers to it by torque (FaceDirection: controllers3 move.c), a knock
//  turning it, it turns back
static void xr_body_follow(ecs* world, entity character, float delta) {
    if (!zox_has(character, FaceDirection)) {
        return;
    }
    const float3 up = character_up(world, character);
    if (xr_recentred) {
        xr_recentred = 0;   // the body to face the view's straight ahead, the view still
        xr_body_heading = float3_normalize(physics3_flatten(float4_rotate_float3(xr_view_rotation, (float3) { 0, 0, -1 }), up));
        xr_body_room_started = 0;   // the hips under the neck again
    }
    const float3 ahead = physics3_flatten(float4_rotate_float3(quaternion_rotate(xr_view_rotation, xr_head_now_rotation),
        (float3) { 0, 0, -1 }), up);
    if (float3_length(ahead) > 0.1f) {
        const float3 way = float3_normalize(ahead);
        xr_stick_ahead = way;
        const float yaw = atan2f(float3_dot(up, float3_cross(xr_body_heading, way)), float3_dot(xr_body_heading, way));
        const float off = fabsf(yaw);
        if (off > xr_body_follow_start) {
            float turn = (off - xr_body_follow_start) * float_min(1, delta * xr_body_follow_rate);
            if (off - turn > xr_body_follow_angle) {
                turn = off - xr_body_follow_angle;
            }
            xr_body_heading = float4_rotate_float3(quaternion_from_axis_angle(up, yaw > 0 ? turn : -turn), xr_body_heading);
        }
    }   // looking straight up or down: no facing to follow
    zox_getm(character, FaceDirection)->value = xr_body_heading;
}

// the view's start: the body's level facing and heading, where it stands
static void xr_view_start(ecs* world, entity character) {
    xr_view_rotation = quaternion_rotate(xr_body_level(world, character), xr_body_turn_around());
    xr_body_heading = float3_normalize(physics3_flatten(float4_rotate_float3(xr_view_rotation, (float3) { 0, 0, -1 }),
        character_up(world, character)));
    xr_body_stand = zox_getv(character, Position3D);
}

// the right stick's turn: the view turns about the eyes (the lead takes the swing back), the body's heading with it
static void xr_view_turn(ecs* world, entity character, float turn) {
    const entity head = xr_body_head(world, xr_camera);
    const float3 up = character_up(world, character);
    const float4 by = quaternion_from_axis_angle(up, turn);
    const float3 before = zox_valid(head) ? xr_body_eyes_unled(world, xr_camera, head, character, xr_head_now_rotation) : float3_zero;
    xr_view_rotation = float4_normalize(quaternion_rotate(by, xr_view_rotation));
    xr_body_heading = float4_rotate_float3(by, xr_body_heading);
    if (zox_valid(head)) {
        const float3 after = xr_body_eyes_unled(world, xr_camera, head, character, xr_head_now_rotation);
        xr_stick_lead = physics3_flatten(float3_add(xr_stick_lead, float3_sub(before, after)), up);
    }
}

// where the view's body stands now (skeleton_now): carried to the view's facing and the body's standing place (its
//  height held at the last upright one while it's down): the body's turning and tipping never move the view
static skeleton_now xr_body_now(ecs* world, entity character, entity skeleton) {
    skeleton_now now = skeleton_now_get(world, skeleton);
    if (!zox_valid(skeleton)) {
        return now;
    }
    // the view's facing for the body's: the body turning after the view doesn't swing the neck
    const float4 level = xr_stick_started ? quaternion_rotate(xr_view_rotation, quaternion_inverse(xr_body_turn_around())) :
        xr_body_level(world, character);
    float3 stand = zox_getv(character, Position3D);
    if (xr_stick_started && !xr_body_is_upright(world, character)) {
        const float3 up = character_up(world, character);
        stand = float3_add(stand, float3_scale(up, float3_dot(float3_sub(xr_body_stand, stand), up)));
        stand = float3_add(stand, xr_ghost_off);
    }
    const float3 local = zox_has(skeleton, LocalPosition3D) ? zox_getv(skeleton, LocalPosition3D) : float3_zero;
    now.now_position = float3_add(stand, float4_rotate_float3(level, local));
    now.now_rotation = zox_has(skeleton, LocalRotation3D) ? quaternion_rotate(level, zox_getv(skeleton, LocalRotation3D)) : level;
    return now;
}

// the body the eyes and hands are on, in the world: the tracking space's origin and facing
typedef struct {
    float3 position;
    float4 rotation;
    float scale;        // tracked positions scaled to the body (fun/scale.c)
} xr_body_frame;

static inline float4x4 xr_body_frame_matrix(xr_body_frame frame) {
    return float4x4_transform(frame.position, frame.rotation);
}

// a pose tracked in the room (a controller's) into the world, on the body
static inline float3 xr_body_frame_point(xr_body_frame frame, float3 tracked) {
    return float3_add(frame.position, float4_rotate_float3(frame.rotation, float3_scale(tracked, frame.scale)));
}

// the body on the character, where it is now, returns whether the camera's on one
//  - the neck (the head bone's pivot) and the eyes' offset from it are where the hierarchy put them, carried to
//    where physics has moved the character since (skeleton_now), so it's right before the hierarchy runs too
//  - the eyes are the tracked eyes from the head's tracked place (their spread, turning with the head) on the
//    character's eyes (the head bone's swing about its neck), the neck leaned and dropped (the real neck's place,
//    xr_room_walk_system), lower still past the body's crouch
// the view's neck, world, the stick's lead off: leaned and dropped as it is now (bones/ik sys/spine.c, from the head's
//  rest place), the real neck past where the body's reaches (xr_body_view_off), else where the hierarchy left it
static float3 xr_body_neck(ecs* world, entity head, entity character) {
    const entity skeleton = get_skeleton(world, character);
    const skeleton_now now = xr_body_now(world, character, skeleton);
    spine_bones spine;
    if (!zox_has(skeleton, SpineLean) || !spine_bones_find(world, skeleton, &spine) || !zox_has(spine.chest, RestPosition3D)
        || !zox_has(head, RestPosition3D)) {
        return skeleton_now_point(&now, zox_getv(head, Position3D));
    }
    const float3 neck = float3_add(spine_point_local(world, &spine, zox_getv(head, RestPosition3D),
        zox_getv(skeleton, SpineLean), zox_getv(skeleton, HipsShift)), xr_body_view_off);
    return float3_add(now.now_position, float4_rotate_float3(now.now_rotation, neck));
}

// the view's eyes, world, the stick's lead off (xr_body_frame_get): the neck's, the head on it as tracked (its bone
//  placed there, xr_head_bone_system)
static float3 xr_body_eyes_unled(ecs* world, entity camera, entity head, entity character, float4 head_rotation) {
    // the eyes' offset from the neck, in the head's space (+z its face), turned to the tracking space's
    const float3 eyes = xr_body_eyes(world, camera, head, xr_body_rotation(world, character), head_rotation);
    return float3_add(xr_body_neck(world, head, character), eyes);
}

static byte xr_body_frame_get(ecs* world, entity camera, float4 head_rotation, float3 head_position, xr_body_frame* frame) {
    const entity head = xr_body_head(world, camera);
    const entity character = xr_body_character(world);
    if (!zox_valid(head) || !zox_valid(character)) {
        return 0;
    }
    const float4 rotation = xr_body_rotation(world, character);
    const float scale = xr_body_scale(world, character);
    // the eyes, and the stick's lead on the body (world)
    const float3 eyes = float3_add(xr_body_eyes_unled(world, camera, head, character, head_rotation), xr_stick_lead_now(world, character));
    const float3 off = float3_scale(head_position, -scale);
    frame->position = float3_add(eyes, float4_rotate_float3(rotation, off));
    frame->rotation = rotation;
    frame->scale = scale;
    return 1;
}

// the eyes' body on the character, returns whether the camera's on one
static byte xr_body_view(ecs* world, entity camera, float4 head_rotation, float3 head_position, float4x4* body) {
    xr_body_frame frame;
    if (!xr_body_frame_get(world, camera, head_rotation, head_position, &frame)) {
        return 0;
    }
    *body = xr_body_frame_matrix(frame);
    xr_view_scale = frame.scale;
    return 1;
}

#define xr_wall_lids_rate 8.0f      // per second, the lids closing in a wall and opening out of it

// the eyes (between them, as drawn: the lead and the view's offset on) inside a solid block close the lids
static void xr_wall_lids_update(ecs* world, entity character, float delta) {
    const entity terrain = zox_get_link(world, character, TerrainLink);
    xr_body_frame frame;
    byte in = 0;
    if (zox_valid(terrain) && zox_has(terrain, BlockScale) &&
        xr_body_frame_get(world, xr_camera, xr_head_now_rotation, xr_head_now_position, &frame)) {
        in = xr_body_in_wall(world, character, terrain, xr_body_frame_point(frame, xr_head_now_position));
    }
    xr_wall_lids = float_max(0, float_min(1, xr_wall_lids + (in ? delta : -delta) * xr_wall_lids_rate));
}

// the spine's pose for a neck, in the body's space from the hips' pivot at rest (line: the chest's line at rest, hips
//  to neck): its line (to the neck, as long as the line), the hips' shift; returns where its neck is
//  - the neck as far as the line is long: the line turned to it
//  - farther: the line leaned its way (to xr_lean_angle_max from up), short of it
//  - closer: bending, the hips back (away from the neck across the ground, behind if it's straight over them) to
//    xr_bend_back_max, then crouching, the hips down to crouch_max, the line pitched down to it (to
//    xr_bend_angle_max from up)
// the real neck off the body's hips, in the body's space (scaled), from the hips' pivot at rest
static inline float3 xr_body_neck_off(float4 room_to_body, float3 neck_room, float scale) {
    return float4_rotate_float3(room_to_body, float3_scale((float3) {
        neck_room.x - xr_body_hips_room.x, neck_room.y, neck_room.z - xr_body_hips_room.z }, scale));
}

static float3 xr_spine_solve(float3 line, float3 neck, float crouch_max, float bend_min, float3* to_neck, float3* shift) {
    const float length = float3_length(line);
    const float3 across = { neck.x, 0, neck.z };
    const float out = float3_length(across);
    const float3 way = out > 0.0001f ? float3_scale(across, 1 / out) : (float3) { 0, 0, 1 };
    *shift = float3_zero;
    float max_angle = xr_lean_angle_max;
    if (float3_length(neck) < length) {
        float back = sqrtf(float_max(length * length - neck.y * neck.y, 0)) - out;
        back = back < 0 ? 0 : float_min(back, xr_bend_back_max * length);
        const float reach = out + back;
        float drop = sqrtf(float_max(length * length - reach * reach, 0)) - neck.y;
        drop = drop < 0 ? 0 : float_min(drop, crouch_max);
        *shift = (float3) { -way.x * back, -drop, -way.z * back };
        max_angle = xr_bend_angle_max;
    }
    // the line from the shifted hips to the neck, as long as it is, no farther from up than max_angle
    float3 to = float3_sub(neck, *shift);
    float3 direction = float3_length(to) > 0.0001f ? float3_normalize(to) : (float3) { 0, 1, 0 };
    const float angle = acosf(float_max(-1, float_min(1, direction.y)));
    if (angle > max_angle) {
        const float3 flat = { direction.x, 0, direction.z };
        const float3 side = float3_length(flat) > 0.0001f ? float3_normalize(flat) : way;
        direction = float3_add(float3_scale(side, sinf(max_angle)), (float3) { 0, cosf(max_angle), 0 });
    }
    // looking down: pitched forward at least bend_min (the body's +z), the hips back under it: the neck lower, the
    //  view takes the difference (xr_body_view_off)
    const float pitch = asinf(float_max(-1, float_min(1, direction.z)));
    if (bend_min > 0 && pitch < bend_min) {
        direction = (float3) { 0, cosf(bend_min), sinf(bend_min) };
        // the hips (the shift: from their pivot at rest) behind the neck, down if the neck's low (the knees bend),
        //  never up (the legs straight already)
        *shift = (float3) {
            neck.x,
            float_min(shift->y, neck.y - cosf(bend_min) * length),
            float_min(shift->z, neck.z - sinf(bend_min) * length) };
    }
    *to_neck = float3_scale(direction, length);
    return float3_add(*shift, *to_neck);
}

// the room's walk: the spine follows the real neck (xr_spine_solve: leaning, bending, crouching), the hips what it
//  can't reach across the ground; past xr_lean_step_reach a step moves the body (the hips under the neck again) through
//  physics (the view's lead), the feet stepping after; what's left the view takes (xr_body_view_off); a tracking jump
//  (lost, recentred) isn't a step
// the ghost's body while the body's down (doc/design/ghosts.md): the realm's ghost kind (npcs/fun/ghost.c), spawned as
//  it goes down (not only knocked over), gone once it's up (xr_ghost_body_system); placed with its neck on the view's, facing the body's heading
//  (xr_ghost_body_place, DisableMovement: it doesn't float or walk itself). Only it is placed: the view is the player's
static void xr_ghost_body_place(ecs* world, entity character, entity head) {
    if (!zox_valid(xr_ghost_body)) {
        return;
    }
    const float3 neck = xr_body_neck(world, head, character);
    const entity skeleton = get_skeleton(world, xr_ghost_body);
    const entity ghost_head = zox_valid(skeleton) ? zox_get_link(world, skeleton, HeadBoneLink) : 0;
    const float3 off = zox_valid(ghost_head) ? float3_sub(zox_getv(ghost_head, Position3D), zox_getv(xr_ghost_body, Position3D)) :
        float3_scale(character_up(world, character), zox_getv(xr_ghost_body, Bounds3D).y);
    zox_setv(xr_ghost_body, Position3D, float3_sub(neck, off));
    zox_setv(xr_ghost_body, Rotation3D, quaternion_from_to((float3) { 0, 0, 1 }, xr_body_heading));
    zox_setv(xr_ghost_body, Velocity3D, float3_zero);
}

void xr_ghost_body_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    const entity character = xr_body_character(world);
    // (knocked off its feet it's up again in a moment: only its body goes over)
    const byte fallen = zox_valid(character) && zox_has(character, MovementLocks) && zox_getv(character, MovementLocks) & movement_lock_fallen;
    const byte down = it->count && zox_xr_active && zox_valid(character) && xr_stick_started && !fallen &&
        !xr_body_is_upright(world, character);
    if (!down) {
        if (zox_valid(xr_ghost_body)) {
            zox_delete(xr_ghost_body);
        }
        xr_ghost_body = 0;
    } else if (!zox_valid(xr_ghost_body)) {
        const entity realm = zox_get_link(world, character, RealmLink);
        const entity kind = zox_valid(realm) ? realm_ghost_kind(world, realm) : 0;
        if (zox_valid(kind)) {
            xr_ghost_body = spawn_character3(world, kind, realm, zox_get_link(world, character, TerrainLink),
                zox_getv(character, Seed), 0, 0, zox_getv(character, Position3D), zox_getv(character, Rotation3D), NULL);
            zox_add(xr_ghost_body, DisableMovement);
        }
    }
    zox_sys_on_end();
} zoxd_system(xr_ghost_body_system);

void xr_room_walk_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    if (!it->count) {
        return;
    }
    const entity character = xr_body_character(world);
    if (!zox_xr_active || !zox_valid(character) || !xr_body_head(world, xr_camera)) {
        xr_body_room_started = 0;
        xr_body_view_off = float3_zero;
        xr_stick_started = 0;
        xr_stick_lead = float3_zero;
        xr_ghost_off = float3_zero;
        xr_wall_lids = 0;
        return;
    }
    if (!xr_stick_started) {
        xr_view_start(world, character);
    }
    // the stick's lead carried over (the body's where last frame's physics left it), this frame's begun
    xr_stick_lead = xr_stick_lead_now(world, character);
    // the right stick's turn since (rotation.c, xr_stick_turn) turns the view
    if (xr_stick_turn != 0) {
        xr_view_turn(world, character, xr_stick_turn);
        xr_stick_turn = 0;      // used up
    }
    if (xr_body_is_upright(world, character)) {
        xr_body_stand = zox_getv(character, Position3D);
        xr_ghost_off = float3_zero;
    }
    xr_stick_started = 1;
    xr_stick_body_from = zox_getv(character, Position3D);
    xr_stick_body = character;
    xr_stick_frame_velocity = xr_stick_velocity;
    xr_stick_frame_dt = (float) zox_delta_time;
    xr_wall_lids_update(world, character, xr_stick_frame_dt);
    const entity skeleton = get_skeleton(world, character);
    spine_bones spine;
    if (!zox_valid(skeleton) || !spine_bones_find(world, skeleton, &spine)) {
        return;
    }
    if (!zox_has(skeleton, PlantFeet)) {
        zox_add(skeleton, PlantFeet);
    }
    xr_body_follow(world, character, (float) zox_delta_time);
    const float scale = xr_body_scale(world, character);
    const float3 neck_room = xr_neck_room(xr_head_now_rotation, xr_head_now_position);
    const float3 room = { neck_room.x, 0, neck_room.z };
    if (!xr_body_room_started) {
        xr_body_hips_room = room;
    }
    xr_body_room_started = 1;
    float leg = 0.4f;
    {
        const BoneLinks* bones = zox_get(skeleton, BoneLinks);
        ik_leg legs;
        for (int i = 0; bones && i < bones->length; i++) {
            if (zox_valid(bones->value[i]) && zox_has(bones->value[i], ThighBone) && ik_leg_find(world, bones->value[i], &legs)) {
                leg = ik_leg_length(world, &legs);
                break;
            }
        }
    }
    // the chest's line, hips to neck, at rest (the chest's space is the skeleton's unleaned)
    const float3 head_rest = zox_has(spine.head, RestPosition3D) ? zox_getv(spine.head, RestPosition3D) : zox_getv(spine.head, LocalPosition3D);
    const float3 line = float3_sub(head_rest, zox_getv(spine.hips, LocalPosition3D));
    const float4 level = xr_body_level(world, character);
    const float4 room_to_body = quaternion_rotate(quaternion_inverse(level), xr_body_rotation(world, character));
    // looking down: how far the upper body pitches forward (the head below the horizon, room -z ahead)
    const float3 head_ahead = float4_rotate_float3(xr_head_now_rotation, (float3) { 0, 0, -1 });
    const float look_down = asinf(float_max(-1, float_min(1, -head_ahead.y)));
    const float look_bend = float_min(xr_look_bend_max, float_max(0, (look_down - xr_look_bend_start) * xr_look_bend_rate));
    float3 off = xr_body_neck_off(room_to_body, neck_room, scale);
    float3 step = float3_zero;
    // the neck past a lean's reach across the ground: a step, the hips under it again (the feet both after it)
    if (sqrtf(off.x * off.x + off.z * off.z) > xr_lean_step_reach * float3_length(line)) {
        step = float4_rotate_float3(level, (float3) { off.x, 0, off.z });
        xr_body_hips_room = room;
        off = xr_body_neck_off(room_to_body, neck_room, scale);
    }
    if (float3_length(step) > 0.5f + xr_lean_step_reach * float3_length(line)) {
        step = float3_zero;     // a tracking jump: recentred under the neck
    }
    float3 to_neck, shift;
    const float3 wanted = float3_add(line, off);
    float3 reached = xr_spine_solve(line, wanted, xr_crouch_max * leg, look_bend, &to_neck, &shift);
    // within it, what the spine can't reach across the ground the hips take (HipsShift), the feet planted: the body
    //  never drifts leaning
    const float3 past = { wanted.x - reached.x, 0, wanted.z - reached.z };
    shift = float3_add(shift, past);
    reached = float3_add(reached, past);
    // what the body can't reach the view takes, so the eyes are where the player's are
    xr_body_view_off = float3_sub(wanted, reached);
    if (float3_length(xr_body_view_off) > xr_body_view_off_max) {
        xr_body_view_off = float3_scale(float3_normalize(xr_body_view_off), xr_body_view_off_max);
    }
    const float4 lean = quaternion_from_to(line, to_neck);
    if (zox_has(skeleton, SpineLean) && zox_has(skeleton, HipsShift)) {
        zox_getm(skeleton, SpineLean)->value = lean;
        zox_getm(skeleton, HipsShift)->value = shift;
    } else {
        zox_setv(skeleton, SpineLean, lean);
        zox_setv(skeleton, HipsShift, shift);
    }
    // the step leads the view, the move walks the body after it (movement.c player3_move_xr)
    if (!zox_has(character, DisableMovement)) {
        xr_stick_lead = float3_add(xr_stick_lead, (float3) { step.x, 0, step.z });
    } else if (!xr_body_is_upright(world, character)) {
        xr_ghost_off = physics3_flatten(float3_add(xr_ghost_off, step), character_up(world, character));
        const float leash = xr_ghost_leash * scale;
        if (float3_length(xr_ghost_off) > leash) {
            xr_ghost_off = float3_scale(float3_normalize(xr_ghost_off), leash);
        }
    }
    xr_ghost_body_place(world, character, xr_body_head(world, xr_camera));
    zox_sys_on_end();
} zoxd_system(xr_room_walk_system);

// the player's head bone turns as the headset: the body's facing, the head's turn, turned back to the bone's +z
//  - in the character's space: the turn around, the head's, the turn around back; then off its parent's, the chest's
//    lean (SpineLean, its local turn: bones/ik sys/spine.c), so the head turns as the headset whatever the chest does
//    (it turned by both: looking down the chest pitched forward and the head past the eyes, they went through the
//    head to its back, tst xr_look_down)
//  - off its chest as it's turned this frame (spine_lean_system and spine_twist_system, zoxp_follow), not the walk's
//    newer lean: the head drawn is where the eyes are (fun/body.c xr_body_eyes_unled)
//  - the head goes where the view goes past the body's reach (xr_body_view_off), the eyes with it: they rose from its
//    face into its hat's brim (tst xr_lean)
// multi threaded, the xr camera its one entity (one worker runs it), zoxp_locals after the walk (the same worker):
//  after physics turned the body (in zoxp_physics it raced the spin, the head turned off the eyes, tst xr_lean), before
//  the hierarchy; head_look_system leaves it (HeadHeld)
void xr_head_bone_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    if (!zox_xr_active || !it->count) {
        return;
    }
    const entity character = xr_body_character(world);
    const entity skeleton = zox_valid(character) ? get_skeleton(world, character) : 0;
    const entity head = zox_valid(skeleton) ? zox_get_link(world, skeleton, HeadBoneLink) : 0;
    if (!zox_valid(head)) {
        return;
    }
    if (zox_has(head, OscillatePosition3D)) {
        zox_remove(head, OscillatePosition3D);
    }
    if (!zox_has(head, HeadHeld)) {
        zox_add(head, HeadHeld);
    }
    const entity chest = zox_get_parent(world, head);
    const float4 chest_inverse = quaternion_inverse(zox_getv(chest, LocalRotation3D));
    zox_getm(head, LocalRotation3D)->value = quaternion_rotate(chest_inverse, xr_body_head_local(world, character, xr_head_now_rotation));
    if (!zox_has(head, RestPosition3D)) {
        zox_setv(head, RestPosition3D, zox_getv(head, LocalPosition3D));
        return;
    }
    // on the view's neck, the stick's lead on (xr_body_neck), from the chest as the hierarchy places it: the body
    //  turned off the view, its lean a frame behind, its reach and the lead left the eyes off its face (tst xr_lean);
    //  knocked down (the view holds its standing height) only its reach's
    const float3 rest = zox_getv(head, RestPosition3D);
    if (!xr_body_is_upright(world, character)) {
        zox_getm(head, LocalPosition3D)->value = float3_add(rest, float4_rotate_float3(chest_inverse, xr_body_view_off));
        return;
    }
    const skeleton_now now = skeleton_now_get(world, skeleton);
    const float3 neck = float3_add(xr_body_neck(world, head, character), xr_stick_lead_now(world, character));
    const float3 on_skeleton = float4_rotate_float3(quaternion_inverse(now.now_rotation), float3_sub(neck, now.now_position));
    zox_getm(head, LocalPosition3D)->value = float4_rotate_float3(chest_inverse, float3_sub(on_skeleton, zox_getv(chest, LocalPosition3D)));
    zox_sys_on_end();
} zoxd_system(xr_head_bone_system);

// the head is posed by the camera's worker, its bones are bodies by their skeleton's (bone_bodies_system, zoxp_bodies): they
//  wait for it at a merge, as at a phase's barrier (zox_phase_barrier), one only a headset's game has (tst xr_head_frame)
void xr_head_sync_system(iter* it) {
    zox_sys_on_begin();
    (void) it;
    zox_sys_on_end();
} zoxd_system(xr_head_sync_system);

// a body placed (its Placed event, place_character: a teleport, a test's), not any set of its Position3D (a save's
//  notify sets it too, it dropped the lead mid walk): the view goes with it, no lead left to walk it back to where it was
//  - a spawn's or a respawn's is another body (xr_stick_body), no lead on it either
void xr_body_placed_event(iter* it) {
    zox_sys_begin();
    zox_sys_in(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        if (e == xr_stick_body) {
            xr_stick_lead = float3_zero;
            xr_stick_body_from = position->value;
        }
    }
}

// a body gone through a portal (its PortalTraversed event): the view turned with it, its lead and this frame's stick too,
//  so the eyes come out where they went in
//  - one the way out turns over (a floor's to a wall's): the body's stood up again, the view turned about its up as far as
//    the body's heading was, and led clear of a wall it comes out of: the view doesn't move with the body's speed, it'd
//    stay in the portal, the body pulled back in after it
void xr_body_traversed_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        const entity exit = zox_get_link(world, e, PortalExit);
        const entity entry = zox_valid(exit) ? zox_get_link(world, exit, PortalLink) : 0;
        if (e != xr_stick_body || !xr_stick_started || !zox_valid(entry)) {
            continue;
        }
        const quad3 in = portal_quad(world, entry), out = portal_quad(world, exit);
        const float3 up = character_up(world, e);
        float4 turn = quad3_turn(&in, &out);
        if (float3_dot(float4_rotate_float3(turn, up), up) > 0.999f) {
            xr_stick_lead = float4_rotate_float3(turn, xr_stick_lead);
            xr_stick_body_from = quad3_carry(&in, &out, xr_stick_body_from);
        } else {
            const float3 ahead = physics3_flatten(float4_rotate_float3(xr_body_level(world, e), (float3) { 0, 0, 1 }), up);
            turn = quaternion_from_axis_angle(up, float3_angle_about(xr_body_heading, ahead, up));
            const obb box = obb_new(position->value, zox_getv(e, Rotation3D), zox_getv(e, Bounds3D));
            const float clear = obb_reach(&box, quad3_normal(&out)) + portal_lead - quad3_local(&out, position->value).z;
            xr_stick_lead = float3_scale(physics3_flatten(quad3_normal(&out), up), float_max(0, clear));
            xr_stick_body_from = position->value;
        }
        xr_view_rotation = float4_normalize(quaternion_rotate(turn, xr_view_rotation));
        xr_body_heading = float4_rotate_float3(turn, xr_body_heading);
        xr_stick_ahead = float4_rotate_float3(turn, xr_stick_ahead);
        xr_stick_velocity = float4_rotate_float3(turn, xr_stick_velocity);
        xr_stick_frame_velocity = float4_rotate_float3(turn, xr_stick_frame_velocity);
        xr_ghost_off = physics3_flatten(float4_rotate_float3(turn, xr_ghost_off), up);
        xr_body_stand = position->value;
    }
}

void zox_systems_xr_body(ecs* world) {
    zox_on_add(xr_body_placed_event, [in] transforms3.Position3D, [none] characters3.Placed);
    zox_on_add(xr_body_traversed_event, [in] transforms3.Position3D, [none] portals.PortalTraversed);
    // multi threaded, the xr camera its one entity (one worker runs it), after physics and the trails barrier: it
    //  leads the view (xr_stick_lead, read by the move next frame), turns the body (the hierarchy after its barrier
    //  places it), leans the spine (SpineLean, HipsShift: the head, spine, feet and hands read it next frame, all
    //  the same frame's); a frame late, the body catching up anyway. In zoxp_update it raced the move (Rotation3D),
    //  the stick (xr_stick_lead) and the mouse turn (xr_stick_turn)
    zox_system(xr_room_walk_system, zoxp_locals, [none] cameras.XrCamera);
    zox_system(xr_head_bone_system, zoxp_locals, [none] cameras.XrCamera, [out] ZoxSync());
    zox_system(xr_head_sync_system, zoxp_locals, [none] ZoxSync);
    zox_system_1(xr_ghost_body_system, zoxp_spawn, [none] cameras.XrCamera);
    // off without a headset (xr_systems_boot)
    zox_set_enabled_id(ecs_id(xr_room_walk_system), 0);
    zox_set_enabled_id(ecs_id(xr_head_bone_system), 0);
    zox_disable(zox_id(xr_head_sync_system));
    zox_set_enabled_id(ecs_id(xr_ghost_body_system), 0);
}
