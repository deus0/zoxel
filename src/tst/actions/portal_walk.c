// tst: portal_walk, the portal skill played: a player shoots two portals onto two walls, looks and walks through
//  - two walls of two blocks built by it on its ground; the realm's portal skill on its bar, used by its press, aimed by
//    its view
//  - the way out is seen through each; walking into the blue one it comes out of the red one, its view turned with it
//  - near the blue one its aim is on the floor past the red one, what it sees there
//  - then half in the blue one, seen from the side: its body on both sides
//  - then a villager walks in: out of the red one the same, whole, its skeleton with it, once
//  - then a third shot, at the floor: the blue one's there now, the first gone, the red one where it was; dropped into it
//    from four metres up the player's thrown out of the wall as fast as it fell
//  - then the game ends, its realm unloaded with both open: no portal or view is left, nor a frame or render buffer
//  - saves portal_blue, portal_red, portal_in, portal_out, portal_half, portal_npc, portal_floor and portal_fall.bmp
//  - run: bash bsh/tst.sh portal_walk, then look at the eight
#define zox_tst_pw_x 12     // the walls: across x, and z, blocks from its feet
#define zox_tst_pw_z 8
int zox_tst_pw_stage = 0, zox_tst_pw_frames = 0, zox_tst_pw_ends = 0;
int3 zox_tst_pw_feet;
entity zox_tst_pw_skill = 0, zox_tst_pw_portals[2];
float3 zox_tst_pw_look, zox_tst_pw_last;
entity zox_tst_pw_npc = 0, zox_tst_pw_head = 0;        // the villager, what the camera was on
int zox_tst_pw_through = 0, zox_tst_pw_split = 0;     // the villager's: times through, frames on both sides
float zox_tst_pw_fell = 0;                              // its speed into the floor
float3 zox_tst_pw_red;                                  // the second one's place
int zox_tst_pw_fbos = 0, zox_tst_pw_rbos = 0;          // on the gpu before the portals

static void zox_tst_pw_next(void) {
    zox_tst_pw_stage++;
    zox_tst_pw_frames = 0;
}

static float3 zox_tst_pw_at(float x, float y, float z, float scale) {
    const int3 f = zox_tst_pw_feet;
    return (float3) { (f.x + x) * scale, (f.y + y) * scale, (f.z + z) * scale };
}

// the player's view turned at a place, 1 once it's drawn so
static byte zox_tst_pw_face(ecs* world, entity character, float3 target) {
    const entity camera = zox_get_link(world, character, CameraLink);
    const float3 way = float3_normalize(float3_sub(target, zox_getv(camera, Position3D)));
    zox_setv(character, Rotation3D, quaternion_from_axis_angle(float3_up, atan2f(way.x, way.z)));
    zox_setv(camera, LocalRotation3D, euler_to_quaternion((float3) { asinf(way.y), is_camera_positive_z ? M_PI : 0, 0 }));
    return float3_dot(float4_rotate_float3(zox_getv(camera, Rotation3D), (float3) { 0, 0, -1 }), way) > 0.9999f;
}

static void zox_tst_pw_shoot(const char* name) {
    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(name));
}

static int zox_tst_pw_views(ecs* world) {
    int count = 0;
    zox_each_begin(PortalPicture);
        count += zox_valid(zox_get_link(world, e, PortalView));
    zox_each_end();
    return count;
}

// the views with a picture
static int zox_tst_pw_drawn(ecs* world) {
    int count = 0;
    zox_each_begin(PortalPicture);
        count += zox_valid(zox_get_link(world, e, PortalView)) && zox_get(e, PortalPicture)->drawn;
    zox_each_end();
    return count;
}

// its last use is over, another can begin
static byte zox_tst_pw_skill_idle(ecs* world, entity skill) {
    return !zox_getv(skill, ActivateBegin) && !zox_getv(skill, Activate) &&
        !(zox_has(skill, WarmupAt) && zox_getv(skill, WarmupAt)) && !(zox_has(skill, WarmupState) && zox_getv(skill, WarmupState)) &&
        !(zox_has(skill, CooldownAt) && zox_getv(skill, CooldownAt)) && !(zox_has(skill, CooldownState) && zox_getv(skill, CooldownState));
}

// a body put somewhere, still
static void zox_tst_pw_put(ecs* world, entity e, float3 at) {
    zox_setv(e, Position3D, at);
    zox_setv(e, Velocity3D, float3_zero);
}

static entity zox_tst_pw_realm_skill(ecs* world, entity realm) {
    entity found = 0;
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], PortalCast)) {
                found = it.entities[i];
            }
        }
    }
    return found;
}

// a floor and two walls, one block each: along x the first's, along z the second's
static void zox_tst_pw_build(ecs* world, entity terrain, entity realm) {
    const BlockLinks* blocks = zox_get(realm, BlockLinks);
    byte kinds[3] = { 0 };
    int found = 0;
    for (int i = 0; i < blocks->length && found < 3; i++) {
        const entity b = blocks->value[i];
        if (zox_valid(b) && !zox_has(b, BlockVox) && !zox_has(b, BlockFiller) && zox_has(b, BlockCollider) &&
            zox_getv(b, BlockCollider) == zox_block_solid) {
            kinds[found++] = i + 1;
        }
    }
    zox_tst_check(found == 3, "the realm has [%i] solid blocks, not 3", found);
    for (int x = -2; x <= zox_tst_pw_x + 1; x++) for (int z = -8; z <= zox_tst_pw_z + 1; z++) for (int y = -1; y < 9; y++) {
        const byte voxel = y < 0 ? kinds[0] : x >= zox_tst_pw_x ? kinds[1] : z >= zox_tst_pw_z ? kinds[2] : 0;
        const int3 f = zox_tst_pw_feet;
        terrain_queue_voxel(world, terrain, (int3) { f.x + x, f.y + y, f.z + z }, voxel, 0);
    }
}

// are the floor and both walls there, the room between them clear, and nothing left to make
static byte zox_tst_pw_built(ecs* world, entity terrain) {
    const float scale = zox_getv(terrain, BlockScale);
    const float3 from = zox_tst_pw_at(4, 1.5f, 1.5f, scale);
    const float3 ends[3] = { zox_tst_pw_at(4, -1, 1.5f, scale), zox_tst_pw_at(zox_tst_pw_x + 1, 1.5f, 1.5f, scale), zox_tst_pw_at(4, 1.5f, zox_tst_pw_z + 1, scale) };
    const float want[3] = { 1.5f * scale, (zox_tst_pw_x - 4) * scale, (zox_tst_pw_z - 1.5f) * scale };
    for (byte i = 0; i < 3; i++) {
        float3 point, normal;
        if (!voxel_ground_ray(world, terrain, from, ends[i], &point, &normal) || fabsf(float3_distance(from, point) - want[i]) > 0.05f) {
            return 0;
        }
    }
    return !zox_tst_terrain_busy(world, terrain);
}

byte zox_tst_portal_walk_ready(ecs* world) {
    if (zox_tst_pw_stage < 100 && !zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    zox_tst_progress(zox_tst_pw_stage * 10000 + zox_tst_pw_frames++);
    if (zox_tst_pw_stage >= 100) {
        zox_tst_waiting = "the game to end";
        if (zox_getv(local_game, GameState) != zox_game_none) {
            return 0;
        }
        zox_tst_waiting = "the portals' views and buffers to go";
        return !zox_tst_pw_views(world) && zox_gpu_fbos_live <= zox_tst_pw_fbos && zox_gpu_rbos_live <= zox_tst_pw_rbos;
    }
    const entity character = zox_tst_player_character(world), terrain = local_terrain;
    const entity camera = zox_get_link(world, character, CameraLink), realm = zox_get_link(world, character, RealmLink);
    const float scale = zox_getv(terrain, BlockScale);
    if (!zox_valid(camera)) {
        zox_tst_waiting = "the player's camera";
        return 0;
    }
    entity* p = zox_tst_pw_portals;
    switch (zox_tst_pw_stage) {
        case 0: {
            const float3 at = zox_getv(character, Position3D);
            zox_tst_pw_feet = real_position_to_block_position((float3) { at.x, at.y - zox_getv(character, Bounds3D).y + scale * 0.5f, at.z }, scale);
            zox_tst_pw_build(world, terrain, realm);
            const entity realm_skill = zox_tst_pw_realm_skill(world, realm);
            const entity actionbar = zox_get_child_by_id(world, character, zox_id(Actionbar));
            const entity slot = zox_valid(actionbar) ? zox_get_empty_slot(world, actionbar) : 0;
            zox_tst_check(zox_valid(realm_skill) && zox_valid(slot), "the realm has no portal skill, or the bar no slot");
            if (!zox_valid(realm_skill) || !zox_valid(slot)) {
                return 1;
            }
            zox_tst_check(zox_valid(zox_get_link(world, realm_skill, TextureLink)), "the skill has no icon");
            zox_tst_pw_skill = spawn_user_skill(world, character, realm_skill);
            zox_set_link(world, slot, DataLink, zox_tst_pw_skill);
            zox_add(slot, DataDirty);
            zox_setv(character, ActionIndex, zox_getv(slot, ChildIndex));
            zox_setv(character, Position3D, zox_tst_pw_at(4, 0, 0, scale));
            zox_tst_pw_next();
            return 0;
        }
        case 1:
            zox_tst_waiting = "the walls";
            if (!zox_tst_pw_built(world, terrain)) {
                zox_tst_pw_put(world, character, float3_add(zox_tst_pw_at(4, 0.1f, 0, scale), (float3) { 0, zox_getv(character, Bounds3D).y, 0 }));
            } else if (zox_getv(character, Grounded) == ground_state_grounded) {
                zox_tst_pw_next();
            }
            return 0;
        case 2:
        case 4: {
            zox_tst_waiting = "a portal aimed and shot";
            if (zox_tst_pw_stage == 2) {
                zox_tst_pw_fbos = zox_gpu_fbos_live;
                zox_tst_pw_rbos = zox_gpu_rbos_live;
            }
            const float3 target = zox_tst_pw_stage == 2 ? zox_tst_pw_at(zox_tst_pw_x, 1.8f, 2, scale) : zox_tst_pw_at(1, 1.8f, zox_tst_pw_z, scale);
            if (zox_tst_pw_face(world, character, target) && zox_tst_pw_skill_idle(world, zox_tst_pw_skill)) {
                zox_setv(zox_tst_pw_skill, ActivateBegin, zox_dirty_trigger);
                zox_tst_pw_next();
            }
            return 0;
        }
        case 3:
        case 5: {
            const byte slot = zox_tst_pw_stage == 5;
            zox_tst_waiting = "the portal to open";
            p[slot] = portal_cast_of(world, character, slot);
            if (!zox_valid(p[slot])) {
                return 0;
            }
            const float2 size = zox_getv(p[slot], Size2);
            const float3 body = zox_getv(character, Bounds3D);
            zox_log("[tst] portal_walk: a body [%.2f %.2f %.2f] opens one [%.2f %.2f]", body.x * 2, body.y * 2, body.z * 2, size.x, size.y);
            zox_tst_check(size.x == scale && size.y == scale * 2, "it's [%.2f %.2f], not a block across and two up", size.x, size.y);
            zox_tst_check(fabsf(zox_getv(p[slot], Position3D).y - zox_tst_pw_at(0, 1, 0, scale).y) < 0.01f, "it doesn't stand on the floor");
            const float3 at = zox_getv(p[slot], Position3D), n = float4_rotate_float3(zox_getv(p[slot], Rotation3D), (float3) { 0, 0, 1 });
            zox_log("[tst] portal_walk: [%i] at [%.2f %.2f %.2f] facing [%.1f %.1f %.1f]", slot, at.x, at.y, at.z, n.x, n.y, n.z);
            zox_tst_pw_next();
            return 0;
        }
        case 6:
        case 7:
            zox_tst_waiting = "the view through a portal";
            if (zox_tst_pw_face(world, character, zox_getv(p[zox_tst_pw_stage - 6], Position3D)) && zox_tst_pw_drawn(world) &&
                zox_getv(p[zox_tst_pw_stage - 6], PortalOpened) == 1 && !zox_screenshot_request[0]) {
                zox_tst_check(zox_gpu_fbos_live > zox_tst_pw_fbos && zox_gpu_rbos_live > zox_tst_pw_rbos, "a view has no buffers, nothing to give back");
                zox_tst_pw_shoot(zox_tst_pw_stage == 6 ? "portal_blue.bmp" : "portal_red.bmp");
                zox_tst_pw_next();
            }
            return 0;
        case 8: {
            // in front of the blue one, then into it
            zox_tst_waiting = "a screenshot, then in front of the first";
            if (zox_screenshot_request[0]) {
                return 0;
            }
            const float3 door = zox_getv(p[0], Position3D);
            const float3 at = { door.x - 0.6f, zox_getv(character, Position3D).y, door.z + 0.15f };     // not quite straight at it
            if (!zox_tst_pw_ends) {
                zox_tst_pw_ends = 1;
                zox_tst_pw_put(world, character, at);
            }
            // its aim goes in too: the floor past the other, not the wall this one is on
            const RaycastVoxelData* aim = raycast_of(world, character);
            const quad3 out = portal_quad(world, p[1]);
            zox_tst_waiting = "its aim to go through";
            if (zox_tst_pw_face(world, character, (float3) { door.x, door.y - 0.4f, door.z }) && aim->result == rayhit_terrain && quad3_distance(&out, aim->hit) < 2) {
                zox_tst_pw_last = zox_getv(character, Position3D);
                zox_tst_pw_ends = 0;
                zox_tst_pw_next();
            }
            return 0;
        }
        case 9: {
            zox_tst_waiting = "walking through";
            const float3 at = zox_getv(character, Position3D), door = zox_getv(p[0], Position3D);
            if (float3_distance(at, zox_tst_pw_last) > 1) {
                const quad3 in = portal_quad(world, p[0]), out = portal_quad(world, p[1]);
                const float3 look = float4_rotate_float3(zox_getv(camera, Rotation3D), (float3) { 0, 0, -1 });
                const float3 want = float4_rotate_float3(quad3_turn(&in, &out), zox_tst_pw_look);
                const float3 v = zox_getv(character, Velocity3D);
                zox_log("[tst] portal_walk: out at [%.2f %.2f %.2f], moving [%.2f %.2f %.2f], looking [%.2f %.2f %.2f]",
                    at.x, at.y, at.z, v.x, v.y, v.z, look.x, look.y, look.z);
                zox_tst_check(quad3_distance(&out, at) < 1, "it came out [%.2f] from the other portal", quad3_distance(&out, at));
                zox_tst_check(float3_dot(look, want) > 0.99f, "its view didn't turn with it [%.3f]", float3_dot(look, want));
                zox_tst_check(float3_dot(v, quad3_normal(&out)) > 1, "it isn't moving out of it [%.2f]", float3_dot(v, quad3_normal(&out)));
                zox_tst_pw_shoot("portal_out.bmp");
                zox_tst_pw_ends = 0;
                zox_tst_pw_next();
                return 0;
            }
            zox_tst_pw_look = float4_rotate_float3(zox_getv(camera, Rotation3D), (float3) { 0, 0, -1 });
            zox_tst_pw_last = at;
            zox_setv(character, Velocity3D, ((float3) { 2, zox_getv(character, Velocity3D).y, 0 }));
            if (door.x - at.x < 0.75f && zox_tst_pw_ends == 0) {
                zox_tst_pw_shoot("portal_in.bmp");
                zox_tst_pw_ends = 1;
            }
            return 0;
        }
        case 10: {
            // half in the blue one, the camera off its head and by the side, both walls in view
            zox_tst_waiting = "a body half through";
            if (zox_screenshot_request[0]) {
                return 0;
            }
            const quad3 in = portal_quad(world, p[0]);
            if (!zox_tst_pw_ends) {
                zox_tst_pw_ends = 1;
                zox_tst_pw_put(world, character, (float3) { in.position.x - 1.5f, in.position.y, in.position.z });
                zox_setv(character, Rotation3D, quaternion_from_axis_angle(float3_up, M_PI / 2));
                return 0;
            }
            if (zox_getv(character, Grounded) != ground_state_grounded) {
                return 0;
            }
            if (zox_get_parent(world, camera)) {
                zox_tst_pw_head = zox_get_parent(world, camera);
                zox_set_parent(world, camera, 0);
            }
            const float3 eye = zox_tst_pw_at(1.5f, 5, -5, scale), target = zox_tst_pw_at(7, 1.5f, 5, scale);
            zox_setv(camera, Position3D, eye);
            zox_setv(camera, Rotation3D, camera_look_at(eye, target));
            // moved by its place, the same step each frame: at its speed a slow frame would step it all the way through
            float3 at = zox_getv(character, Position3D);
            const byte there = in.position.x - at.x < 0.04f;
            at.x = float_min(at.x + 0.02f, in.position.x - 0.03f);
            zox_setv(character, Position3D, at);
            zox_setv(character, Velocity3D, ((float3) { 0, zox_getv(character, Velocity3D).y, 0 }));
            if (there && zox_has(character, MeshSplit)) {
                zox_tst_pw_shoot("portal_half.bmp");
                zox_tst_pw_next();
            }
            return 0;
        }
        case 11:
            zox_tst_waiting = "the last screenshot";
            zox_setv(character, Velocity3D, float3_zero);
            if (zox_screenshot_request[0]) {
                return 0;
            }
            zox_tst_pw_next();
            return 0;
        case 12: {
            // a villager, the player out of the way
            zox_tst_waiting = "a villager by the first";
            const quad3 in = portal_quad(world, p[0]);
            zox_setv(character, Position3D, float3_add(zox_tst_pw_at(-1, 0.1f, -6, scale), (float3) { 0, zox_getv(character, Bounds3D).y, 0 }));
            zox_setv(character, Velocity3D, float3_zero);
            if (!zox_tst_pw_npc) {
                zox_tst_pw_npc = spawn_character3_npc(world, zox_tst_realm_humanoid(world, realm), realm, terrain, 1, 0, 0,
                    (float3) { in.position.x - 1.5f, in.position.y + 0.1f, in.position.z }, quaternion_from_axis_angle(float3_up, M_PI / 2), NULL);
                return 0;
            }
            if (!zox_has(zox_tst_pw_npc, Npc) || !zox_valid(get_skeleton(world, zox_tst_pw_npc)) || zox_getv(zox_tst_pw_npc, Grounded) != ground_state_grounded) {
                return 0;
            }
            zox_setv(zox_tst_pw_npc, Position3D, ((float3) { in.position.x - 1.2f, zox_getv(zox_tst_pw_npc, Position3D).y, in.position.z }));
            zox_tst_pw_last = zox_getv(zox_tst_pw_npc, Position3D);
            zox_tst_pw_ends = 0;
            zox_tst_pw_next();
            return 0;
        }
        case 13: {
            // walked in, then on till it's whole again
            zox_tst_waiting = "the villager to go through";
            const entity e = zox_tst_pw_npc;
            const quad3 in = portal_quad(world, p[0]), out = portal_quad(world, p[1]);
            zox_setv(e, DefaultBehaviour, zox_behaviour_idle);
            const float3 at = zox_getv(e, Position3D), v = zox_getv(e, Velocity3D);
            zox_tst_pw_split += zox_has(e, MeshSplit);
            if (float3_distance(at, zox_tst_pw_last) > 1 && !zox_tst_pw_through++) {
                zox_log("[tst] portal_walk: the villager out at [%.2f %.2f %.2f], moving [%.2f %.2f %.2f]", at.x, at.y, at.z, v.x, v.y, v.z);
                zox_tst_check(quad3_distance(&out, at) < 1 && float3_dot(v, quad3_normal(&out)) > 1, "the villager didn't walk out of the other");
                const float3 facing = float4_rotate_float3(zox_getv(e, Rotation3D), (float3) { 0, 0, 1 });
                zox_tst_check(float3_dot(facing, quad3_normal(&out)) > 0.8f, "the villager doesn't face the way it goes [%.2f]", float3_dot(facing, quad3_normal(&out)));
            }
            zox_tst_pw_last = at;
            if (!zox_tst_pw_through) {
                zox_setv(e, Rotation3D, quaternion_from_axis_angle(float3_up, M_PI / 2));
                zox_setv(e, Velocity3D, ((float3) { 2, v.y, 0 }));
                if (in.position.x - at.x < 0.25f && !zox_tst_pw_ends) {
                    zox_tst_pw_shoot("portal_npc.bmp");
                    zox_tst_pw_ends = 1;
                }
                return 0;
            }
            if (quad3_distance(&out, at) < 1) {   // on till it is clear of it, however slow the frames
                zox_tst_waiting = "the villager clear of the portal";
                zox_setv(e, Velocity3D, ((float3) { 0, v.y, quad3_normal(&out).z * 1.5f }));
                return 0;
            }
            zox_tst_waiting = "the villager whole again";
            if (zox_has(e, MeshSplit) || zox_has(e, ColliderHole) || zox_is_linked_any(world, e, PortalExit) || zox_getv(e, Grounded) != ground_state_grounded) {
                return 0;
            }
            const float body = float3_distance(zox_getv(get_skeleton(world, e), Position3D), at);
            zox_tst_check(zox_tst_pw_through == 1, "the villager went through [%i] times", zox_tst_pw_through);
            zox_tst_check(zox_tst_pw_split > 0, "the villager was never on both sides");
            zox_tst_check(body < 1, "its skeleton is [%.2f] from it", body);
            zox_tst_check(fabsf(at.y - in.position.y) < 1, "the villager fell out of the world, at [%.2f]", at.y);
            zox_tst_pw_next();
            return 0;
        }
        case 14: {
            // the third shot, the villager gone
            zox_tst_waiting = "a third portal aimed and shot";
            if (zox_valid(zox_tst_pw_npc)) {
                zox_delete(zox_tst_pw_npc);
                zox_tst_pw_red = zox_getv(p[1], Position3D);
                zox_set_parent(world, camera, zox_tst_pw_head);
                zox_tst_pw_put(world, character, float3_add(zox_tst_pw_at(5, 0.1f, -5, scale), (float3) { 0, zox_getv(character, Bounds3D).y, 0 }));
                return 0;
            }
            if (zox_tst_pw_face(world, character, zox_tst_pw_at(5, 0, 1, scale)) && zox_getv(character, Grounded) == ground_state_grounded &&
                zox_tst_pw_skill_idle(world, zox_tst_pw_skill)) {
                zox_setv(zox_tst_pw_skill, ActivateBegin, zox_dirty_trigger);
                zox_tst_pw_next();
            }
            return 0;
        }
        case 15: {
            zox_tst_waiting = "the third portal to open";
            zox_tst_pw_face(world, character, zox_tst_pw_at(5, 0, 1, scale));
            const entity e = portal_cast_of(world, character, 0);
            const byte moved = zox_valid(e) && float4_rotate_float3(zox_getv(e, Rotation3D), (float3) { 0, 0, 1 }).y > 0.99f;
            if (!moved || zox_getv(e, PortalOpened) != 1 || !zox_tst_pw_drawn(world)) {
                return 0;
            }
            int count = 0;
            zox_each_begin(Portal);
                count += zox_get_parent(world, e) == character;     // not a town's
            zox_each_end();
            zox_tst_check(count == 2, "after three shots there are [%i] portals, not 2", count);
            zox_tst_check(portal_cast_of(world, character, 1) == p[1] && float3_distance(zox_getv(p[1], Position3D), zox_tst_pw_red) < 0.001f, "the third shot moved the second portal");
            zox_tst_check(zox_get_link(world, e, PortalLink) == p[1] && zox_get_link(world, p[1], PortalLink) == e, "the floor's isn't linked to the wall's");
            p[0] = e;
            zox_tst_pw_shoot("portal_floor.bmp");
            zox_tst_pw_ends = 0;
            zox_tst_pw_next();
            return 0;
        }
        case 16: {
            zox_tst_waiting = "falling through the floor";
            if (zox_screenshot_request[0] && zox_tst_pw_ends == 0) {
                return 0;
            }
            const quad3 in = portal_quad(world, p[0]), out = portal_quad(world, p[1]);
            const float3 at = zox_getv(character, Position3D), v = zox_getv(character, Velocity3D);
            if (!zox_tst_pw_ends) {
                zox_tst_pw_ends = 1;
                zox_tst_pw_put(world, character, (float3) { in.position.x, in.position.y + 4, in.position.z });
                return 0;
            }
            if (quad3_distance(&out, at) < 1.5f && float3_dot(v, quad3_normal(&out)) > 1) {
                const float speed = float3_dot(v, quad3_normal(&out));
                zox_log("[tst] portal_walk: fell in at [%.2f], out of the wall at [%.2f]", zox_tst_pw_fell, speed);
                zox_tst_check(zox_tst_pw_fell > 5, "it fell only [%.2f] fast", zox_tst_pw_fell);
                zox_tst_check(speed > zox_tst_pw_fell * 0.85f, "it fell in at [%.2f] and came out at [%.2f]", zox_tst_pw_fell, speed);
                const float3 up = float4_rotate_float3(zox_getv(character, Rotation3D), float3_up);
                zox_tst_check(up.y > 0.99f, "it isn't upright out of the wall [%.2f]", up.y);
                zox_tst_pw_shoot("portal_fall.bmp");
                zox_tst_pw_next();
                return 0;
            }
            zox_tst_pw_fell = float_max(zox_tst_pw_fell, -v.y);
            return 0;
        }
        case 17: {
            zox_tst_waiting = "landing";
            if (zox_screenshot_request[0] || zox_getv(character, Grounded) != ground_state_grounded) {
                return 0;
            }
            const float3 at = zox_getv(character, Position3D);
            zox_tst_check(fabsf(at.y - zox_tst_pw_at(0, 0, 0, scale).y) < 3, "it didn't land, it's at [%.2f %.2f %.2f]", at.x, at.y, at.z);
            zox_tst_check(zox_valid(zox_get_link(world, p[0], PortalLink)), "the pair isn't open as the game ends");
            is_end_game_delays = 0;
            zox_setv(local_game, GameStateTarget, zox_game_state_the_end);
            zox_tst_pw_ends = 0;
            zox_tst_pw_stage = 100;
            return 0;
        }
    }
    return 1;
}

void zox_tst_portal_walk_check(ecs* world) {
    zox_tst_check(zox_tst_pw_stage == 100, "it stopped at stage [%i]", zox_tst_pw_stage);
    zox_tst_check(!zox_valid(zox_tst_pw_portals[0]) && !zox_valid(zox_tst_pw_portals[1]), "a portal outlived the game");
    zox_tst_check(!zox_tst_pw_views(world), "[%i] portal views outlived the game", zox_tst_pw_views(world));
    zox_tst_check(!zox_valid(local_realm), "the realm outlived the game");
    zox_tst_check(zox_gpu_fbos_live <= zox_tst_pw_fbos && zox_gpu_rbos_live <= zox_tst_pw_rbos, "the game left [%i] frame and [%i] render buffers",
        zox_gpu_fbos_live - zox_tst_pw_fbos, zox_gpu_rbos_live - zox_tst_pw_rbos);
}
