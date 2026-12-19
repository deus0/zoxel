// tst: xr_door, in a new game's start home LT opens its door, faced from inside (TriggerActionB, block_activate_system),
//  on the simulator with the navigator off once playing (the game's default; the menus are navigated to start it)
//  - a whole world (towns aren't in the test level), at a headset's depth (6: the body built to the wearer's height):
//    the player moved two blocks in from its home's door, the head level and facing out
//  - the left hand aims at the door and LT opens it
//  - then the left stick walks the player out through it, the head facing out: a block past the door, out of the home
//    (an open door let them through; its panel's box was off the panel, round its vox's middle, a Quest playtest's
//    stuck doorway), its worn gear (a hat) made 1.5 blocks wide first: gear is drawn, not collided (WornBone)
//  - nothing holds it on the door's line: a Quest play test stood still at its open door (the view's lead was held out
//    of the open door's blocks, solid to block_is_solid_at, and pulled the body back), and the stick walked the body's
//    facing, eased up to 20 degrees off the head's, into the frame beside the door
//  - xr_door_down: the same looking down (42 degrees, as that play test)
//  - run: bash bsh/tst.sh xr_door
int zox_tst_xr_door_stage = 0;
int zox_tst_xr_door_frames = 0;
int3 zox_tst_xr_door_at;
byte zox_tst_xr_door_faced = 0;
byte zox_tst_xr_door_opened = 0;
int2 zox_tst_xr_door_way;        // the home's facing, out its door
int zox_tst_xr_door_worn = 0;    // its worn gear's bones, widened
float zox_tst_xr_door_look_down = 0;   // radians the head's pitched down walking out (xr_door_down: a play test's 42)
float zox_tst_xr_door_out = -9;        // how far the player got past the door (blocks, along the home's facing)

static inline byte zox_tst_xr_door_open(ecs* world) {
    return terrain_active_at(world, local_terrain, zox_tst_xr_door_at) != 0;
}

// the player's home's door (its base), the character stood two blocks in from it
static inline byte zox_tst_xr_door_home(ecs* world, entity character) {
    entity homes[zox_children_capacity];
    const uint count = zox_valid(player_spawn_town) ?
        zox_get_children_by_id(world, player_spawn_town, homes, zox_children_capacity, zox_id(Home)) : 0;
    if (!count) {
        return 0;
    }
    const TownHome h = town_home(world, homes[0]);
    const int z = home_half_local(&h).y;
    const int2 door = int2_add(h.center, build_turn(h.facing, 0, z));
    const int2 stand = int2_add(h.center, build_turn(h.facing, 0, z - 2));
    zox_tst_xr_door_way = int2_sub(door, stand);
    zox_tst_xr_door_at = (int3) { door.x, h.floor + 2, door.y };
    const float scale = zox_getv(local_terrain, BlockScale);
    const float3 at = { (stand.x + 0.5f) * scale, (h.floor + 2) * scale + zox_getv(character, Bounds3D).y + 0.01f,
        (stand.y + 0.5f) * scale };
    place_character(world, character, at);
    zox_setv(character, Velocity3D, float3_zero);
    zox_log("[tst] xr_door: home [%s] facing [%i], its door [%i %i %i]", zox_get_name(homes[0]), h.facing,
        zox_tst_xr_door_at.x, zox_tst_xr_door_at.y, zox_tst_xr_door_at.z);
    return 1;
}

// the caster's ray is on the door (either of its blocks)
static inline byte zox_tst_xr_door_aimed(ecs* world, entity caster) {
    const RaycastVoxelData* ray = zox_get(caster, RaycastVoxelData);
    if ((ray->result != rayhit_terrain && ray->result != rayhit_block_vox) || !zox_valid(ray->chunk) ||
        !zox_has(ray->chunk, ChunkPosition)) {
        return 0;
    }
    int3 base;
    const entity realm = zox_get_parent(world, local_terrain);
    const entity kind = multi_block_base_at(world, local_terrain, realm, chunk_block_position(world, ray->chunk, ray->positionl), &base);
    return kind && zox_has(kind, BlockDoor) && int3_equals(base, zox_tst_xr_door_at);
}

static inline void zox_tst_xr_door_face(float pitch) {
    const float3 view = float4_rotate_float3(xr_view_rotation, (float3) { 0, 0, -1 });
    const float yaw = atan2f(-zox_tst_xr_door_way.x, -zox_tst_xr_door_way.y) - atan2f(-view.x, -view.z);
    xr_script_head_euler = (float3) { pitch, yaw, 0 };
}

static inline byte zox_tst_xr_door_facing_out(void) {
    const float along = xr_stick_ahead.x * zox_tst_xr_door_way.x + xr_stick_ahead.z * zox_tst_xr_door_way.y;
    return along > 1.98f;   // the door is two blocks from the start, so a unit heading along it has a dot of two
}

byte zox_tst_xr_door_ready(ecs* world) {
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
        return 0;
    }
    const entity character = xr_body_character(world);
    if (!zox_valid(character) || !xr_body_head(world, xr_camera) || !zox_valid(local_terrain)) {
        zox_tst_waiting = "the xr camera on the character's head";
        return 0;
    }
    const int f = ++zox_tst_xr_door_frames;
    zox_tst_progress(zox_tst_xr_door_stage * 1000 + f);
    xr_script_buttons[zox_btn_lt] = 0;
    switch (zox_tst_xr_door_stage) {
        case 0:
            zox_tst_waiting = "the start home";
            if (f == 1) {
                xr_navigator_set(world, 0);
            }
            if (f > 30 && zox_tst_xr_door_home(world, character)) {
                zox_tst_xr_door_stage++;
                zox_tst_xr_door_frames = 0;
            }
            return f > 600;
        case 1: {
            zox_tst_waiting = "the head facing out and the left hand's ray on the start home's door";
            const entity left = xr_controllers[xr_hand_left];
            if (!zox_valid(left)) {
                return 0;
            }
            zox_tst_xr_door_face(0);
            const float scale = zox_getv(local_terrain, BlockScale);
            zox_tst_xr_hand_aim_point(world, xr_hand_left, voxel_to_real_position(zox_tst_xr_door_at, scale, scale));
            if (zox_tst_xr_door_facing_out() && zox_tst_xr_door_aimed(world, left)) {
                zox_tst_xr_door_faced = 1;
                zox_tst_xr_door_stage++;
                zox_tst_xr_door_frames = 0;
            }
            return 0;
        }
        case 2: {
            zox_tst_waiting = "the left hand aimed at the door and LT opening it";
            const entity left = xr_controllers[xr_hand_left];
            if (zox_tst_xr_door_open(world)) {
                zox_tst_xr_door_opened = 1;
                xr_script_point_on[xr_hand_left] = 0;
                zox_tst_xr_door_stage++;
                zox_tst_xr_door_frames = 0;
                return 0;
            }
            if (zox_valid(left)) {
                const float scale = zox_getv(local_terrain, BlockScale);
                zox_tst_xr_hand_aim_point(world, xr_hand_left, voxel_to_real_position(zox_tst_xr_door_at, scale, scale));
                xr_script_buttons[zox_btn_lt] = zox_tst_xr_door_aimed(world, left);
            }
            return 0;
        }
        case 3: {
            zox_tst_waiting = "the player grounded and facing out through the open door";
            if (f == 1) {
                zox_tst_xr_door_home(world, character);  // back in line with it
                const entity skeleton = get_skeleton(world, character);
                const BoneLinks* bones = zox_valid(skeleton) ? zox_get(skeleton, BoneLinks) : NULL;
                for (int i = 0; bones && i < bones->length; i++) {
                    if (zox_has(bones->value[i], WornBone)) {
                        float3 size = zox_getv(bones->value[i], BoneSize);
                        size.x = size.z = 0.75f * zox_getv(local_terrain, BlockScale);
                        zox_setv(bones->value[i], BoneSize, size);
                        zox_tst_xr_door_worn++;
                    }
                }
            }
            // the head straight out its way, on the view's facing (turned as the body was), pitched down (xr_door_down)
            zox_tst_xr_door_face(-zox_tst_xr_door_look_down);
            if (f > 1 && zox_getv(character, Grounded) && zox_tst_xr_door_facing_out()) {
                zox_tst_xr_door_stage++;
                zox_tst_xr_door_frames = 0;
            }
            return 0;
        }
        case 4: {
            zox_tst_xr_door_face(-zox_tst_xr_door_look_down);
            xr_sim_script_left_stick = (float2) { 0, 1 };
            const float3 p = float3_scale(zox_getv(character, Position3D), 1 / zox_getv(local_terrain, BlockScale));
            const float2 way = { zox_tst_xr_door_way.x * 0.5f, zox_tst_xr_door_way.y * 0.5f };   // 2 blocks: a unit
            zox_tst_xr_door_out = (p.x - zox_tst_xr_door_at.x - 0.5f) * way.x + (p.z - zox_tst_xr_door_at.z - 0.5f) * way.y;
            static char waiting[192];
            const float3 move = zox_getv(character, MoveDirection);
            snprintf(waiting, sizeof(waiting),
                "walking through the door, distance [%.2f] blocks, position [%.2f %.2f %.2f], move [%.2f %.2f %.2f], grounded [%i]",
                zox_tst_xr_door_out, p.x, p.y, p.z, move.x, move.y, move.z, zox_getv(character, Grounded));
            zox_tst_waiting = waiting;
            if (zox_tst_xr_door_out > 1.0f || f > 300) {
                xr_sim_script_left_stick = float2_zero;
                xr_script_head_euler = float3_zero;
                return 1;
            }
            return 0;
        }
    }
    return 0;
}

void zox_tst_xr_door_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_xr_door_faced, "the head never faced out with the left hand's ray on the home's door");
    zox_tst_check(zox_tst_xr_door_opened, "LT didn't open the door the player faced");
    zox_log("[tst] xr_door: walked [%.2f] blocks past the open door, looking down [%.2f] radians, [%i] worn bones 1.5 blocks wide",
        zox_tst_xr_door_out, zox_tst_xr_door_look_down, zox_tst_xr_door_worn);
    zox_tst_check(zox_tst_xr_door_worn > 0, "the player wore no gear (a hat)");
    zox_tst_check(zox_tst_xr_door_out > 1.0f, "stuck [%.2f] blocks past the open door", zox_tst_xr_door_out);
}

// the simulator in a whole world (its homes), as zox_tst_xr_sim_setup without the test level
void zox_tst_xr_door_setup() {
    zox_xr_sim = 1;
    zox_xr_active = 1;
    zox_huds3D = 1;
    xr_navigating = 1;
    xr_depth_defaults(local_world);
}

void zox_tst_xr_door_down_setup() {
    zox_tst_xr_door_setup();
    zox_tst_xr_door_look_down = 0.74f;
}

void zox_tsts_xr_door(ecs* world) {
    zox_tst_add("xr_door", zox_tst_xr_door_ready, zox_tst_xr_door_check, 240);
    zox_tst_set_setup("xr_door", zox_tst_xr_door_setup, 1);
    zox_tst_set_game("xr_door");
    zox_tst_add("xr_door_down", zox_tst_xr_door_ready, zox_tst_xr_door_check, 240);
    zox_tst_set_setup("xr_door_down", zox_tst_xr_door_down_setup, 1);
    zox_tst_set_game("xr_door_down");
}
