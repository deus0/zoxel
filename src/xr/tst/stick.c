// tst: xr_stick, stick locomotion through the real controller, character physics and XR body systems
//  - the XR body fixture (body_fixture.c): a box body on bare floor and wall collision chunks, no game, streaming or
//    rendering; it waits for its complete two-legged skeleton, eyes and view scale to settle, not a fixed spawn delay
//  - 72 and 90 fps: the view walks at its top speed three frames after input, steadily, and stops three after release
//  - turning while walking keeps that speed; turning still doesn't swing the eyes sideways
//  - the body walks by physics and recentres after release; at the wall it stays behind while the led eyes and near
//    plane stay out of the wall, with the lead capped
//  - knocked (tipped 1.3 rad, the stick held ahead): the view stays still and level while it's down, it gets up by its
//    balance, then walks
//  - in water (a voxel whose collider is air, over the floor): the view walks at its top speed as on land, the body
//    after it (any voxel stopped the view's lead, in a lake it couldn't walk or swim)
//  - the body and its head camera are checked every frame: a dead body or detached view fails instead of measuring air
//  - run: bash bsh/tst.sh xr_stick
#define zox_tst_xs_phases 7
#define zox_tst_xs_knock_frame 30
#define zox_tst_xs_input_start 30
#define zox_tst_xs_walk_frames 30
#define zox_tst_xs_phase_cap 150
const char* zox_tst_xs_names[zox_tst_xs_phases] = { "72fps", "90fps", "turning", "turning still", "wall", "knocked", "water" };
const double zox_tst_xs_dts[zox_tst_xs_phases] = { 1.0 / 72.0, 1.0 / 90.0, 1.0 / 72.0, 1.0 / 72.0, 1.0 / 72.0, 1.0 / 72.0, 1.0 / 72.0 };
#define zox_tst_xs_water_phase 6
int zox_tst_xs_phase = 0;
int zox_tst_xs_frame = 0;
int zox_tst_xs_walk_end = 0;
int zox_tst_xs_settled = 0;
float3 zox_tst_xs_eyes_last;
float zox_tst_xs_min[zox_tst_xs_phases], zox_tst_xs_max[zox_tst_xs_phases], zox_tst_xs_stopped[zox_tst_xs_phases];
float zox_tst_xs_lead_after[zox_tst_xs_phases];
byte zox_tst_xs_recentered[zox_tst_xs_phases];
float zox_tst_xs_top = 0;
float3 zox_tst_xs_from, zox_tst_xs_dir;
float zox_tst_xs_face = -1;
float zox_tst_xs_eyes_most = -1;
float zox_tst_xs_body_moved = -1;
float zox_tst_xs_lead_most = 0;
int zox_tst_xs_eyes_in = 0;
byte zox_tst_xs_wall_contact = 0;
float4 zox_tst_xs_knock_view;
float3 zox_tst_xs_knock_eyes;
float zox_tst_xs_knock_turned = -1;     // the view's turn while it was down
float zox_tst_xs_knock_tilt = -1;       // the view's up off the world's, the whole phase
float zox_tst_xs_knock_moved = -1;      // the eyes moved while it was down
float zox_tst_xs_knock_walked = -1;     // the eyes moved, a second after it got up
int zox_tst_xs_knock_up = -1;           // frames down

static inline float zox_tst_xs_wall_face(ecs* world, entity character, float eye_height) {
    const float scale = zox_getv(zox_tst_xs_terrain, BlockScale);
    for (float d = 0.3f; d < 2.0f; d += 0.01f) {
        float3 p = float3_add(zox_tst_xs_from, float3_scale(zox_tst_xs_dir, d));
        p.y = eye_height;
        if (terrain_voxel_at(world, zox_tst_xs_terrain, real_position_to_block_position(p, scale)) > 0) {
            return d;
        }
    }
    return -1;
}

static inline void zox_tst_xs_next_phase();

// knocked: tipped at rest, the stick held ahead from then on
static byte zox_tst_xs_knocked(ecs* world, entity character, int f) {
    if (f == 0) {
        zox_set_link(world, character, TerrainLink, zox_tst_xs_floor);
        zox_tst_xs_reset_body(world, character);
        return 0;
    }
    const float3 eyes = zox_tst_xr_body_eyes();
    const float3 view_up = float4_rotate_float3(xr_view_rotation, float3_up);
    if (f >= zox_tst_xs_knock_frame) {
        zox_tst_xs_knock_tilt = float_max(zox_tst_xs_knock_tilt, acosf(float_min(1, float3_dot(view_up, float3_up))));
    }
    if (f == zox_tst_xs_knock_frame) {
        zox_tst_xs_knock_view = xr_view_rotation;
        zox_tst_xs_knock_eyes = eyes;
        const float4 rotation = zox_getv(character, Rotation3D);
        const float3 side = float4_rotate_float3(rotation, (float3) { 1, 0, 0 });
        zox_setv(character, Rotation3D, quaternion_rotate(quaternion_from_axis_angle(side, 1.3f), rotation));
        xr_sim_script_left_stick = (float2) { 0, 1 };
        return 0;
    }
    if (f < zox_tst_xs_knock_frame) {
        return 0;
    }
    const int since = f - zox_tst_xs_knock_frame;
    if (zox_tst_xs_knock_up < 0 && xr_body_is_upright(world, character)) {
        zox_tst_xs_knock_up = since;
    } else if (zox_tst_xs_knock_up < 0) {
        zox_tst_xs_knock_turned = float_max(zox_tst_xs_knock_turned,
            2 * acosf(float_min(1, fabsf(float4_dot(xr_view_rotation, zox_tst_xs_knock_view)))));
        zox_tst_xs_knock_moved = float_max(zox_tst_xs_knock_moved, float3_distance(eyes, zox_tst_xs_knock_eyes));
    }
    if ((zox_tst_xs_knock_up >= 0 && since >= zox_tst_xs_knock_up + 72) || since > 600) {
        const float3 d = float3_sub(eyes, zox_tst_xs_knock_eyes);
        zox_tst_xs_knock_walked = sqrtf(d.x * d.x + d.z * d.z);
        zox_tst_xs_next_phase();
    }
    return 0;
}

static inline void zox_tst_xs_next_phase() {
    zox_tst_xs_phase++;
    zox_tst_xs_frame = 0;
    zox_tst_xs_settled = 0;
    xr_sim_script_left_stick = float2_zero;
    xr_sim_script_stick = float2_zero;
}

byte zox_tst_xr_stick_ready(ecs* world) {
    if (zox_tst_xs_fixture_stage < 3) {
        zox_tst_xs_fixture_ready(world);
        return 0;
    }
    if (zox_tst_xs_phase == zox_tst_xs_phases) {
        zox_delta_time_override_count = 0;
        zox_delta_time_override = 0;
        xr_sim_script_left_stick = float2_zero;
        xr_sim_script_stick = float2_zero;
        return 1;
    }
    const entity character = xr_body_character(world);
    const int p = zox_tst_xs_phase;
    if (!zox_alive(character) || !xr_body_head(world, xr_camera) ||
        zox_get_link(world, zox_players[0], CharacterLink) != character)
    {
        zox_tst_check(0, "the physics body or its head camera detached in [%s]", zox_tst_xs_names[p]);
        return 1;
    }
    const int f = zox_tst_xs_frame++;
    const float dt = (float) zox_tst_xs_dts[p];
    if (p == 5) {
        zox_delta_time_override = dt;
        zox_delta_time_override_count = 2;
        zox_tst_waiting = zox_tst_xs_names[p];
        zox_tst_progress(p * 1000 + f);
        return zox_tst_xs_knocked(world, character, f);
    }
    const byte wall = p == 4;
    const byte still = p == 3;
    const byte water = p == zox_tst_xs_water_phase;
    zox_delta_time_override = dt;
    zox_delta_time_override_count = 2;
    zox_tst_waiting = zox_tst_xs_names[p];
    zox_tst_progress(p * 1000 + f);
    if (f == 0) {
        zox_tst_xs_terrain = wall ? zox_tst_xs_walls : water ? zox_tst_xs_pool : zox_tst_xs_floor;
        zox_set_link(world, character, TerrainLink, zox_tst_xs_terrain);
        zox_tst_xs_reset_body(world, character);
        zox_tst_xs_min[p] = 1000;
        zox_tst_xs_max[p] = 0;
        zox_tst_xs_stopped[p] = 1000;
        zox_tst_xs_lead_after[p] = 1;
        zox_tst_xs_recentered[p] = 0;
        zox_tst_xs_top = character3_top_speed(world, character).y;
        zox_tst_xs_walk_end = wall ? zox_tst_xs_phase_cap : zox_tst_xs_input_start + zox_tst_xs_walk_frames;
        zox_tst_xs_eyes_last = zox_tst_xr_body_eyes();
        if (wall) {
            zox_tst_xs_wall_contact = 0;
            zox_tst_xs_from = zox_tst_xs_rest;
            zox_tst_xs_dir = float3_normalize(float4_rotate_float3(xr_body_rotation(world, character), (float3) { 0, 0, -1 }));
            zox_tst_xs_dir.y = 0;
            zox_tst_xs_dir = float3_normalize(zox_tst_xs_dir);
            zox_tst_xs_face = -1;
            zox_tst_xs_eyes_most = -1;
            zox_tst_xs_body_moved = -1;
            zox_tst_xs_lead_most = 0;
            zox_tst_xs_eyes_in = 0;
        }
        return 0;
    }
    const float3 eyes = zox_tst_xr_body_eyes();
    const float3 moved = float3_sub(eyes, zox_tst_xs_eyes_last);
    const float elapsed = xr_stick_frame_dt > 0 ? xr_stick_frame_dt : dt;
    const float speed = sqrtf(moved.x * moved.x + moved.z * moved.z) / elapsed;
    zox_tst_xs_eyes_last = eyes;
    const float3 velocity = zox_getv(character, Velocity3D);
    const float body_speed = sqrtf(velocity.x * velocity.x + velocity.z * velocity.z);
    if (wall) {
        const float body_along = float3_dot(float3_sub(zox_getv(character, Position3D), zox_tst_xs_from), zox_tst_xs_dir);
        zox_tst_xs_body_moved = float_max(zox_tst_xs_body_moved, body_along);
        const float eye_along = float3_dot(float3_sub(eyes, zox_tst_xs_from), zox_tst_xs_dir);
        zox_tst_xs_eyes_most = float_max(zox_tst_xs_eyes_most, eye_along);
        const float scale = zox_getv(zox_tst_xs_terrain, BlockScale);
        const float3 ahead = float3_add(eyes, float3_scale(zox_tst_xs_dir, 0.05f));
        zox_tst_xs_eyes_in += terrain_voxel_at(world, zox_tst_xs_terrain, real_position_to_block_position(eyes, scale)) > 0 ||
            terrain_voxel_at(world, zox_tst_xs_terrain, real_position_to_block_position(ahead, scale)) > 0;
        zox_tst_xs_lead_most = float_max(zox_tst_xs_lead_most, float3_length(xr_stick_lead));
        if (f == 2) {
            zox_tst_xs_face = zox_tst_xs_wall_face(world, character, eyes.y);
        }
        // at the wall: its front at the face (its box turned, not slid into the jagged wall's notches)
        if (!zox_tst_xs_wall_contact && f > 20 && body_along > 0.3f && body_speed < 0.03f) {
            zox_tst_xs_wall_contact = 1;
            zox_tst_xs_walk_end = f;
        }
    }
    byte walking = !still && f >= zox_tst_xs_input_start && f < zox_tst_xs_walk_end;
    if (wall && zox_tst_xs_wall_contact) {
        walking = 0;
    }
    xr_sim_script_left_stick = walking ? (float2) { 0, 1 } : float2_zero;
    xr_sim_script_stick = (p == 2 && f >= 15 && f < 27) || (still && f >= zox_tst_xs_input_start && f < zox_tst_xs_walk_end) ?
        (float2) { 1, 0 } : float2_zero;
    if (!wall && f >= zox_tst_xs_input_start + 3 && f < zox_tst_xs_walk_end) {
        if ((p < 3 || water) && (speed < zox_tst_xs_top * 0.97f || speed > zox_tst_xs_top * 1.03f)) {
            zox_log("[tst] xr_stick [%s] frame [%i] speed [%.3f] dt [%.5f] used [%.5f] move [%.4f %.4f] lead [%.4f]",
                zox_tst_xs_names[p], f, speed, dt, elapsed, moved.x, moved.z, float3_length(xr_stick_lead));
        }
        zox_tst_xs_min[p] = float_min(zox_tst_xs_min[p], speed);
        zox_tst_xs_max[p] = float_max(zox_tst_xs_max[p], speed);
    }
    if (!wall && f == zox_tst_xs_walk_end + 3) {
        zox_tst_xs_stopped[p] = speed;
    }
    const byte released = wall ? zox_tst_xs_walk_end < zox_tst_xs_phase_cap && f > zox_tst_xs_walk_end + 3 :
        f > zox_tst_xs_walk_end + 3;
    const float lead = float3_length(xr_stick_lead);
    zox_tst_xs_settled = released && lead < 0.03f && body_speed < 0.05f ? zox_tst_xs_settled + 1 : 0;
    if (zox_tst_xs_settled >= 3 || f >= zox_tst_xs_walk_end + 150) {
        zox_tst_xs_lead_after[p] = lead;
        zox_tst_xs_recentered[p] = zox_tst_xs_settled >= 3;
        zox_tst_xs_next_phase();
    } else if (wall && f >= zox_tst_xs_phase_cap && zox_tst_xs_walk_end == zox_tst_xs_phase_cap) {
        zox_tst_xs_walk_end = f;
    }
    return 0;
}

void zox_tst_xr_stick_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] xr_stick [turning still]: the eyes moved at most [%.3f] m/s", zox_tst_xs_max[3]);
    zox_tst_check(zox_tst_xs_max[3] < 0.05f, "turning on the spot the eyes moved [%.3f] m/s", zox_tst_xs_max[3]);
    for (int p = 0; p < zox_tst_xs_phases; p++) {
        if (p == 4 || p == 5) {
            continue;   // the wall and knocked: their own checks below
        }
        zox_log("[tst] [metric] xr_stick [%s]: speed [%.3f to %.3f] of [%.3f], stopped [%.3f], lead after [%.3f]",
            zox_tst_xs_names[p], zox_tst_xs_min[p], zox_tst_xs_max[p], zox_tst_xs_top, zox_tst_xs_stopped[p], zox_tst_xs_lead_after[p]);
        if (p != 3) {
            zox_tst_check(zox_tst_xs_min[p] > zox_tst_xs_top * 0.97f && zox_tst_xs_max[p] < zox_tst_xs_top * 1.03f,
                "[%s] the view's speed wasn't steady [%.3f to %.3f] of [%.3f]", zox_tst_xs_names[p],
                zox_tst_xs_min[p], zox_tst_xs_max[p], zox_tst_xs_top);
            zox_tst_check(zox_tst_xs_stopped[p] < 0.05f, "[%s] let go the view coasted [%.3f]", zox_tst_xs_names[p], zox_tst_xs_stopped[p]);
        }
        zox_tst_check(zox_tst_xs_recentered[p] && zox_tst_xs_lead_after[p] < 0.03f,
            "[%s] the physics body didn't recentre, lead [%.3f]", zox_tst_xs_names[p], zox_tst_xs_lead_after[p]);
    }
    zox_log("[tst] [metric] xr_stick [wall]: face [%.3f], eyes [%.3f], body [%.3f], lead [%.3f], eyes in [%i], contact [%i]",
        zox_tst_xs_face, zox_tst_xs_eyes_most, zox_tst_xs_body_moved, zox_tst_xs_lead_most, zox_tst_xs_eyes_in, zox_tst_xs_wall_contact);
    zox_tst_check(zox_valid(zox_tst_xs_walls) && zox_tst_xs_face > 0, "no wall found ahead (built [%i])", zox_valid(zox_tst_xs_walls));
    zox_tst_check(zox_tst_xs_wall_contact, "the physics body never settled at the wall");
    zox_tst_check(zox_tst_xs_body_moved > 0.1f && zox_tst_xs_body_moved < 1.0f, "the body went [%.3f] at a wall 1m ahead", zox_tst_xs_body_moved);
    zox_tst_check(zox_tst_xs_eyes_in == 0, "the eyes saw into the wall [%i] frames", zox_tst_xs_eyes_in);
    zox_tst_check(zox_tst_xs_lead_most <= 0.251f, "the view led the body by [%.3f], past its max", zox_tst_xs_lead_most);
    zox_log("[tst] [metric] xr_stick [knocked]: down [%i] frames, the view turned [%.4f] tilted [%.4f], the eyes moved [%.3f], walked after [%.3f]",
        zox_tst_xs_knock_up, zox_tst_xs_knock_turned, zox_tst_xs_knock_tilt, zox_tst_xs_knock_moved, zox_tst_xs_knock_walked);
    zox_tst_check(zox_tst_xs_knock_up > 0 && zox_tst_xs_knock_up < 216, "knocked, it never got up (down [%i] frames)", zox_tst_xs_knock_up);
    zox_tst_check(zox_tst_xs_knock_turned >= 0 && zox_tst_xs_knock_turned < 0.001f, "knocked, the view turned [%f]", zox_tst_xs_knock_turned);
    zox_tst_check(zox_tst_xs_knock_tilt >= 0 && zox_tst_xs_knock_tilt < 0.001f, "knocked, the view tilted [%f]", zox_tst_xs_knock_tilt);
    zox_tst_check(zox_tst_xs_knock_moved >= 0 && zox_tst_xs_knock_moved < 0.05f, "knocked, the eyes moved [%f] while it was down", zox_tst_xs_knock_moved);
    zox_tst_check(zox_tst_xs_knock_walked > 0.3f, "knocked, up again it didn't walk [%f]", zox_tst_xs_knock_walked);
}

void zox_tsts_xr_stick(ecs* world) {
    (void) world;
    zox_tst_add("xr_stick", zox_tst_xr_stick_ready, zox_tst_xr_stick_check, 60);
    zox_tst_set_setup("xr_stick", zox_tst_xr_stick_setup, 1);
}
