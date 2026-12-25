// tst: zoxball_throw, a zoxball played: a player throws the realm's zoxball at a slime, twice
//  - first as it sees it: in its hand, flying, springing back open, the slime drawn in, wobbling, then the ball bursts and
//    the slime's back
//  - then seen from the side, slowed (the realm's clock), one that holds: caught, picked up walking to it
//  - saves zoxball_0_held (the stack's next, in the hand), _1_hand, _2_flight, _3_open, _4_draw, _5_shut, _6_wobble, _7_strain, _8_escape .bmp and the side's
//    zoxball_side_* of the same, _9_caught
//  - run: bash bsh/tst.sh zoxball_throw, then look at them
int zox_tst_zt_stage = 0, zox_tst_zt_frames = 0, zox_tst_zt_ends = 0;
double zox_tst_zt_time = 0;
int3 zox_tst_zt_feet;
entity zox_tst_zt_balls = 0, zox_tst_zt_slime = 0;
uint zox_tst_zt_shots = 0;      // a bit a picture taken this throw
#define zox_tst_zt_x 5          // blocks ahead it stands (half metres: a throw's a few metres)

static void zox_tst_zt_next(void) {
    zox_tst_zt_stage++;
    zox_tst_zt_frames = 0;
    zox_tst_zt_shots = 0;
    zox_tst_zt_time = zox_current_time;
}

static float3 zox_tst_zt_at(float x, float y, float z, float scale) {
    const int3 f = zox_tst_zt_feet;
    return (float3) { (f.x + x) * scale, (f.y + y) * scale, (f.z + z) * scale };
}

static byte zox_tst_zt_shoot(byte side, byte bit, const char* name) {
    if ((zox_tst_zt_shots >> bit) & 1 || zox_screenshot_request[0]) {
        return 0;
    }
    char file[64];
    snprintf(file, sizeof(file), "zoxball_%s%i_%s.bmp", side ? "side_" : "", bit, name);
    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(file));
    zox_tst_zt_shots |= 1u << bit;
    return 1;
}

static void zox_tst_zt_face(ecs* world, entity character, float3 target) {
    const entity camera = zox_get_link(world, character, CameraLink);
    const float3 way = float3_normalize(float3_sub(target, zox_getv(camera, Position3D)));
    zox_setv(character, Rotation3D, quaternion_from_axis_angle(float3_up, atan2f(way.x, way.z)));
    zox_setv(camera, LocalRotation3D, euler_to_quaternion((float3) { asinf(way.y), is_camera_positive_z ? M_PI : 0, 0 }));
}

static entity zox_tst_zt_ball(ecs* world) {
    entity ball = 0;
    zox_each_begin(Zoxball);
        ball = e;
    zox_each_end();
    return ball;
}

// the ball's pictures as it goes through its stages
static void zox_tst_zt_film(ecs* world, entity ball, byte side) {
    const float t = zox_getv(ball, ZoxballTime);
    if (zox_has(ball, ZoxballInHand) && t > 0.12f) {
        zox_tst_zt_shoot(side, 1, "hand");
    } else if (zox_has(ball, ZoxballFlying) && t > 0.04f) {
        zox_tst_zt_shoot(side, 2, "flight");
    } else if (zox_has(ball, ZoxballCatching)) {
        if (t > zoxball_shut_end) {
            zox_tst_zt_shoot(side, 5, "shut");
        } else if (t > 0.6f && t < zoxball_draw_end) {
            zox_tst_zt_shoot(side, 4, "draw");
        } else if (t > 0.18f && t < 0.4f) {
            zox_tst_zt_shoot(side, 3, "open");
        }
    } else if (zox_has(ball, ZoxballDeciding)) {
        const float2 tilt = zox_getv(ball, ZoxballTilt);
        if (zox_getv(ball, ZoxballOpen) > 0.08f) {
            zox_tst_zt_shoot(side, 7, "strain");
        } else if (fabsf(tilt.x) > 0.2f) {
            zox_tst_zt_shoot(side, 6, "wobble");
        }
    } else if (zox_has(ball, ZoxballSealed) && t > 0.1f) {
        zox_tst_zt_shoot(side, 9, "caught");
    }
}

static entity zox_tst_zt_child(ecs* world, entity realm, entity id, byte links) {
    entity found = 0;
    if (links) {
        zox_each_link(world, realm, CharacterLinks, meta) {
            if (!found && zox_has_id(meta, id)) {
                found = meta;
            }
        }
        return found;
    }
    return zox_get_child_by_id(world, realm, id);
}

byte zox_tst_zoxball_throw_ready(ecs* world) {
    if (zox_tst_zt_stage < 100 && !zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    zox_tst_progress(zox_tst_zt_stage * 10000 + zox_tst_zt_frames++);
    if (zox_tst_zt_stage >= 100) {
        zox_tst_waiting = "the game to end";
        return zox_getv(local_game, GameState) == zox_game_none && zox_tst_zt_ends++ > 30;
    }
    const double t = zox_current_time - zox_tst_zt_time;
    const entity character = zox_tst_player_character(world), terrain = local_terrain;
    const entity camera = zox_get_link(world, character, CameraLink), realm = zox_get_link(world, character, RealmLink);
    const float scale = zox_getv(terrain, BlockScale);
    if (!zox_valid(camera)) {
        zox_tst_waiting = "the player's camera";
        return 0;
    }
    const entity slime = zox_tst_zt_slime, ball = zox_tst_zt_ball(world);
    const float3 stand = float3_add(zox_tst_zt_at(0.5f, 0.02f, 0.5f, scale), (float3) { 0, zox_getv(character, Bounds3D).y, 0 });
    switch (zox_tst_zt_stage) {
        case 0: {
            const float3 at = zox_getv(character, Position3D);
            zox_tst_zt_feet = real_position_to_block_position((float3) { at.x, at.y - zox_getv(character, Bounds3D).y + scale * 0.5f, at.z }, scale);
            const BlockLinks* blocks = zox_get(realm, BlockLinks);
            byte kind = 0;
            for (int i = 0; i < blocks->length && !kind; i++) {
                const entity b = blocks->value[i];
                if (zox_valid(b) && !zox_has(b, BlockVox) && !zox_has(b, BlockFiller) && zox_has(b, BlockCollider) && zox_getv(b, BlockCollider) == zox_block_solid) {
                    kind = i + 1;
                }
            }
            for (int x = -4; x <= 14; x++) for (int z = -8; z <= 8; z++) for (int y = -1; y < 8; y++) {
                const int3 f = zox_tst_zt_feet;
                terrain_queue_voxel(world, terrain, (int3) { f.x + x, f.y + y, f.z + z }, y < 0 ? kind : 0, 0);
            }
            const entity kind_item = zox_tst_zt_child(world, realm, zox_id(ItemZoxball), 0);
            const entity actionbar = zox_get_child_by_id(world, character, zox_id(Actionbar));
            const entity slot = zox_valid(actionbar) ? zox_get_empty_slot(world, actionbar) : 0;
            zox_tst_check(zox_valid(kind_item) && zox_valid(slot), "the realm has no zoxball, or the bar no slot");
            if (!zox_valid(kind_item) || !zox_valid(slot)) {
                return 1;
            }
            zox_tst_check(zox_valid(zox_get_link(world, kind_item, TextureLink)), "it has no icon");
            zox_tst_check(fabsf(item_held_size(world, kind_item, 0.03f, 1) - zoxball_held) < 0.001f, "it's held [%.2f] wide", item_held_size(world, kind_item, 0.03f, 1));
            uint others = 0;
            // the other kinds in the bar beside it, seen in the pictures
            entity_array_d* kinds = zox_children_collect(world, realm, zox_id(ItemZoxball));
            for (size_t i = 0; i < kinds->size; i++) {
                if (kinds->data[i] != kind_item) {
                    const entity beside = zox_get_empty_slot_n(world, actionbar, 1 + others++);
                    zox_set_link(world, beside, DataLink, spawn_user_item(world, character, kinds->data[i]));
                    zox_add(beside, DataDirty);
                }
            }
            dispose_entity_array_d(kinds);
            zox_tst_zt_balls = spawn_user_item(world, character, kind_item);
            zox_setv(zox_tst_zt_balls, Quantity, 2);
            zox_set_link(world, slot, DataLink, zox_tst_zt_balls);
            zox_add(slot, DataDirty);
            zox_setv(character, ActionIndex, zox_getv(slot, ChildIndex));
            zox_tst_zt_next();
            return 0;
        }
        case 1: {
            zox_tst_waiting = "the floor";
            if (t < 2) {
                zox_setv(character, Position3D, stand);
                zox_setv(character, Velocity3D, float3_zero);
                return 0;
            }
            const entity meta = zox_tst_zt_child(world, realm, zox_id(CharacterSlime), 1);
            zox_tst_check(zox_valid(meta), "the realm has no slime");
            entity_array_d* dropped = zox_each_collect(world, zox_id(Pickup));      // what was dug up for the floor
            for (size_t i = 0; i < dropped->size; i++) {
                zox_delete(dropped->data[i]);
            }
            dispose_entity_array_d(dropped);
            if (!zox_valid(meta)) {
                return 1;
            }
            zox_tst_zt_slime = spawn_character3_npc(world, meta, realm, terrain, 7, 0, 0, zox_tst_zt_at(zox_tst_zt_x, 1.2f, 0.5f, scale),
                quaternion_from_axis_angle(float3_up, -M_PI / 2), NULL);
            zox_tst_zt_next();
            return 0;
        }
        case 2:
        case 5: {
            zox_tst_waiting = "a slime to throw at";
            zox_setv(character, Position3D, stand);
            zox_setv(character, Velocity3D, float3_zero);
            const byte side = zox_tst_zt_stage == 5;
            const float3 post = { zox_tst_zt_at(zox_tst_zt_x, 0, 0, scale).x, zox_getv(slime, Position3D).y, stand.z };
            zox_setv(slime, Position3D, post);      // it wanders, and is after the player
            if (side) {
                if (zox_get_parent(world, camera) && t > 0.4) {
                    zox_set_parent(world, camera, 0);
                }
                if (t > 0.5) {
                    const float3 eye = zox_tst_zt_at(2.6f, 2.6f, -4.4f, scale), target = zox_tst_zt_at(2.8f, 1, 0.5f, scale);
                    zox_setv(camera, Position3D, eye);
                    zox_setv(camera, Rotation3D, camera_look_at(eye, target));
                    zox_setv(character, RaycastAim, post);
                }
            }
            if (!side || t < 0.4) {
                zox_tst_zt_face(world, character, post);
            }
            if (t > 0.8) {
                zox_tst_zt_shoot(side, 0, "held");
            }
            if (t > 1.5) {
                const entity health = zox_get_child_by_id(world, slime, zox_id(StatHealth));
                zox_setv(health, StatValue, 1);
                zox_setv(realm, ClockScale, side ? 0.35f : 0.6f);     // slowed, to be seen
                zox_setv(zox_tst_zt_balls, ActivateBegin, zox_dirty_trigger);
                zox_tst_zt_next();
            }
            return 0;
        }
        case 3:
        case 6: {
            const byte side = zox_tst_zt_stage == 6;
            zox_tst_waiting = "the ball to do its work";
            if (t > 40) {
                zox_tst_check(0, "the ball never finished");
                return 1;
            }
            if (!ball) {
                if (zox_tst_zt_frames < 40) {
                    return 0;
                }
                zox_tst_check(!side, "a ball that holds went");
                zox_tst_check(!zox_is_disabled(slime), "it's still in a ball that's gone");
                zox_tst_check(get_item_quantity(world, zox_tst_zt_balls) == 1, "[%i] balls left, not 1", get_item_quantity(world, zox_tst_zt_balls));
                zox_tst_zt_next();
                return 0;
            }
            if (zox_has(ball, ZoxballMissed)) {
                zox_tst_check(0, "it missed");
                return 1;
            }
            if (zox_has(ball, ZoxballDeciding) && zox_getv(ball, ZoxballTime) < 0.2f) {
                zox_setm(ball, ZoxballHolds, side ? zoxball_wobbles : 1);
            }
            zox_tst_zt_film(world, ball, side);
            if (side && zox_has(ball, ZoxballSealed) && zox_getv(ball, ZoxballTime) > 0.8f) {
                zox_tst_check(!zox_is_linked_any(world, slime, PalOwner), "it's owned before it's picked up");
                zox_setv(realm, ClockScale, 1);
                zox_tst_zt_next();
            }
            return 0;
        }
        case 4:
            zox_tst_waiting = "it back out";
            if (zox_has(slime, PalReleased)) {
                if (zox_getv(slime, PalReleased) > 0.12f) {
                    zox_tst_zt_shoot(0, 8, "escape");
                }
                return 0;
            }
            zox_tst_check(zox_getv(slime, Scale1) > 0.9f, "it's [%.2f] its size", zox_getv(slime, Scale1));
            zox_setv(realm, ClockScale, 1);
            zox_tst_zt_next();
            return 0;
        case 7:
            zox_tst_waiting = "the ball picked up";
            if (ball) {
                zox_setv(character, Position3D, float3_add(zox_getv(ball, Position3D), (float3) { -0.8f, zox_getv(character, Bounds3D).y, 0 }));
                return 0;
            }
            zox_tst_check(!zox_valid(zox_tst_zt_balls), "both thrown, there's a stack yet");
            zox_tst_check(zox_valid(slime) && zox_get_link(world, slime, PalOwner) == pal_owner_of(world, character), "it's no one's");
            if (zox_screenshot_request[0]) {
                return 0;
            }
            is_end_game_delays = 0;
            zox_setv(local_game, GameStateTarget, zox_game_state_the_end);
            zox_tst_zt_stage = 100;
            return 0;
    }
    return 1;
}

void zox_tst_zoxball_throw_check(ecs* world) {
    zox_tst_check(zox_tst_zt_stage == 100, "it stopped at stage [%i]", zox_tst_zt_stage);
    zox_tst_check(!zox_tst_zt_ball(world), "a ball outlived the game");
    zox_tst_check(!zox_valid(zox_tst_zt_slime), "the caught slime outlived the game");
}
