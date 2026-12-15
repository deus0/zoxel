// tst: xr_hand_rays, in play each hand's ray is its trigger's (fun/controller.c xr_hand_rays_sync), on the simulator
//  - the head pitched down, the hands held ahead of it: each controller casts the voxel ray from its aim (its Position3D,
//    Rotation3D), its drawn line from there along it to the block it hits; the head's ray not cast (RaycastHanded)
//  - a door placed on the block the left ray hits, the hands held still (scripted aims), the head looking up away: RT
//    and LT pressed the same frame (the right hand turned back, off the door), RT held on: LT opens the door (the left
//    controller's ray, its own TriggerActionB), each RT action (TriggerActionA active, the character's ray) on the
//    block the right ray hits, the first the same frame as LT's
//  - the hands lost (not tracked): the head's ray is the character's again; a second door where the head looks, LT
//    opens it, the first left as it was
//  - run: bash bsh/tst.sh xr_hand_rays
int zox_tst_xr_hr_stage = 0;
int zox_tst_xr_hr_frames = 0;
int3 zox_tst_xr_hr_doors[2];
byte zox_tst_xr_hr_handed = 0;      // the character's and camera's rays RaycastHanded with hands tracked
byte zox_tst_xr_hr_line = 0;        // the left line from the controller's aim to its ray's hit
byte zox_tst_xr_hr_left_opened = 0;
int zox_tst_xr_hr_rt_hits = 0;      // RT's actions (TriggerActionA active) on the right ray's block
int zox_tst_xr_hr_rt_off = 0;       // on another
byte zox_tst_xr_hr_same_frame = 0;  // LT's use and RT's action the same frame
byte zox_tst_xr_hr_head = 0;        // hands lost: the character's ray cast again (no RaycastHanded)
byte zox_tst_xr_hr_head_opened = 0;
byte zox_tst_xr_hr_first_kept = 0;

static inline void zox_tst_xr_hr_next() {
    zox_tst_xr_hr_stage++;
    zox_tst_xr_hr_frames = 0;
}

// the block a ray hit, in the terrain
static inline byte zox_tst_xr_hr_hit(ecs* world, entity caster, int3* block) {
    if (!zox_valid(caster) || !zox_has(caster, RaycastVoxelData)) {
        return 0;
    }
    const RaycastVoxelData* ray = zox_get(caster, RaycastVoxelData);
    if (ray->result != rayhit_terrain || !zox_valid(ray->chunk)) {
        return 0;
    }
    *block = chunk_block_position(world, ray->chunk, ray->positionl);
    return 1;
}

// a door on the block hit (its base the block above), returns whether placed
static inline byte zox_tst_xr_hr_door(ecs* world, entity caster, byte i) {
    int3 hit;
    if (!zox_tst_xr_hr_hit(world, caster, &hit)) {
        return 0;
    }
    zox_tst_xr_hr_doors[i] = (int3) { hit.x, hit.y + 1, hit.z };
    const entity realm = zox_get_parent(world, local_terrain);
    const byte door = zox_getv(zox_tst_fplace_block(world, realm, zox_id(BlockDoor)), BlockIndex);
    return zox_tst_place_supported(world, local_terrain, realm, zox_tst_xr_hr_doors[i], door, 0);
}

// Aim a simulated hand from below the head at a point in the world.
static inline void zox_tst_xr_hand_aim_point(ecs* world, byte hand, float3 point) {
    const float3 from = zox_getv(xr_controllers[hand], Position3D);
    const float3 along = float4_rotate_float3(quaternion_inverse(zox_getv(xr_camera, Rotation3D)),
        float3_normalize(float3_sub(point, from)));
    xr_script_point_place[hand] = (float3) { hand == xr_hand_right ? 0.18f : -0.18f, -0.25f, -0.25f };
    xr_script_point_euler[hand] = (float3) { asinf(along.y), atan2f(-along.x, -along.z), 0 };
    xr_script_point_on[hand] = 1;
}

static inline byte zox_tst_xr_hr_open(ecs* world, byte i) {
    return terrain_active_at(world, local_terrain, zox_tst_xr_hr_doors[i]) != 0;
}

// the left line starts at its controller's aim, along its ray, and ends at its ray's hit
static inline byte zox_tst_xr_hr_line_matches(ecs* world) {
    const entity device = xr_controllers[xr_hand_left];
    const float6 line = zox_getv(xr_hand_rays[xr_hand_left], LineData3D);
    const float3 start = { line.x, line.y, line.z }, end = { line.w, line.u, line.v };
    const float3 origin = zox_getv(device, Position3D);
    const float3 along = float4_rotate_float3(zox_getv(device, Rotation3D), (float3) { 0, 0, -1 });
    const RaycastVoxelData* ray = zox_get(device, RaycastVoxelData);
    const float3 drawn = float3_normalize(float3_sub(end, start));
    zox_log("[tst] xr_hand_rays: line from [%.3f] off the aim, [%.3f] off its ray, its end [%.3f] off the hit",
        float3_distance(start, origin), float3_distance(drawn, along), float3_distance(end, ray->hit));
    return float3_distance(start, origin) < 0.001f && float3_distance(drawn, along) < 0.001f &&
        float3_distance(end, ray->hit) < 0.01f;
}

// the hands held where they are now (scripted aims, in the room), so the head turns alone, the right turned aside
static inline void zox_tst_xr_hr_hold_hands(ecs* world) {
    for (byte i = 0; i < 2; i++) {
        xr_sim_runtime.aim(world, i, &xr_sim_script_aims[i], &xr_sim_script_aim_rotations[i]);
    }
    // the right turned back, off the door onto the ground behind: RT's punches don't break the door
    xr_sim_script_aim_rotations[xr_hand_right] = quaternion_rotate(quaternion_from_axis_angle(float3_up, 3.0f), xr_sim_script_aim_rotations[xr_hand_right]);
    xr_sim_script_aims_on = 1;
}

byte zox_tst_xr_hand_rays_ready(ecs* world) {
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
        return 0;
    }
    const entity character = xr_body_character(world);
    if (!zox_valid(character) || !xr_body_head(world, xr_camera) || !zox_valid(local_terrain)) {
        zox_tst_waiting = "the xr camera on the character's head";
        return 0;
    }
    const entity left = xr_controllers[xr_hand_left];
    const int f = ++zox_tst_xr_hr_frames;
    zox_tst_progress(zox_tst_xr_hr_stage * 1000 + f);
    xr_script_buttons[zox_btn_lt] = 0;
    switch (zox_tst_xr_hr_stage) {
        case 0:
            zox_tst_waiting = "the left hand's ray on the ground";
            xr_script_head_euler = (float3) { -1.1f, 0, 0 };
            if (f > 30 && zox_tst_xr_hr_door(world, left, 0)) {
                zox_tst_xr_hr_handed = zox_has(character, RaycastHanded) && zox_has(xr_camera, RaycastHanded);
                zox_tst_xr_hr_hold_hands(world);
                zox_tst_xr_hr_next();
            }
            return f > 600;
        case 1:
            zox_tst_waiting = "LT on the door by the left ray, the head looking away";
            xr_script_head_euler = (float3) { 0.6f, 0, 0 };
            if (f == 40) {
                zox_tst_xr_hr_line = zox_tst_xr_hr_line_matches(world);
            }
            // both pressed the same frame, RT held on
            xr_script_buttons[zox_btn_rt] = f >= 40 && f < 70;
            xr_script_buttons[zox_btn_lt] = f >= 40 && f < 44;
            if (f > 44 && zox_tst_xr_hr_open(world, 0)) {
                zox_tst_xr_hr_left_opened = 1;
            }
            const byte rt_acts = zox_getv(character, TriggerActionA) == zox_dirty_active;
            if (rt_acts && zox_getv(left, TriggerActionB) == zox_dirty_active) {
                zox_tst_xr_hr_same_frame = 1;
            }
            if (f > 40 && rt_acts) {
                int3 a, b;
                const byte same = zox_tst_xr_hr_hit(world, xr_controllers[xr_hand_right], &a) &&
                    zox_tst_xr_hr_hit(world, character, &b) && int3_equals(a, b);
                zox_tst_xr_hr_rt_hits += same;
                zox_tst_xr_hr_rt_off += !same;
            }
            if (f == 80) {
                zox_log("[tst] xr_hand_rays: RT's actions on the right ray's block [%i], elsewhere [%i]", zox_tst_xr_hr_rt_hits, zox_tst_xr_hr_rt_off);
                zox_tst_xr_hr_next();
            }
            return 0;
        case 2:
            zox_tst_waiting = "the head's ray with the hands lost";
            xr_sim_script_lost = 1;
            xr_sim_script_aims_on = 0;
            xr_script_head_euler = (float3) { -0.6f, 1.6f, 0 };
            if (f > 30 && !zox_has(character, RaycastHanded) && zox_tst_xr_hr_door(world, character, 1)) {
                zox_tst_xr_hr_head = 1;
                zox_tst_xr_hr_next();
            }
            return f > 600;
        case 3:
            zox_tst_waiting = "LT on the door the head looks at";
            xr_script_buttons[zox_btn_lt] = f >= 30 && f < 34;
            if (f > 34 && zox_tst_xr_hr_open(world, 1)) {
                zox_tst_xr_hr_head_opened = 1;
            }
            if (f == 60) {
                zox_tst_xr_hr_first_kept = zox_tst_xr_hr_open(world, 0);
                xr_sim_script_lost = 0;
                xr_script_head_euler = float3_zero;
                return 1;
            }
            return 0;
    }
    return 0;
}

void zox_tst_xr_hand_rays_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_xr_hr_handed, "hands tracked, the head's ray still cast (no RaycastHanded on the character, camera)");
    zox_tst_check(zox_tst_xr_hr_line, "the left line isn't its ray's, from its aim to its hit");
    zox_tst_check(zox_tst_xr_hr_left_opened, "LT didn't open the door the left ray was on");
    zox_tst_check(zox_tst_xr_hr_same_frame, "LT's use and RT's action never fired the same frame");
    zox_tst_check(zox_tst_xr_hr_rt_hits >= 4 && !zox_tst_xr_hr_rt_off, "RT held: [%i] actions on the right ray's block, [%i] elsewhere",
        zox_tst_xr_hr_rt_hits, zox_tst_xr_hr_rt_off);
    zox_tst_check(zox_tst_xr_hr_head, "hands lost, the head's ray wasn't cast");
    zox_tst_check(zox_tst_xr_hr_head_opened, "hands lost, LT didn't open the door the head looked at");
    zox_tst_check(zox_tst_xr_hr_first_kept, "the first door didn't stay open");
}

void zox_tsts_xr_hand_rays(ecs* world) {
    zox_tst_add("xr_hand_rays", zox_tst_xr_hand_rays_ready, zox_tst_xr_hand_rays_check, 120);
    zox_tst_set_setup("xr_hand_rays", zox_tst_xr_sim_setup, 1);
}
