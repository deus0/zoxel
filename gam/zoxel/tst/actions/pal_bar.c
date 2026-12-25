// tst: pal_bar, a pal in the action bar, used from there as a player does
//  - picked, a ball's in the hand; used, the ball's thrown and the pal comes out where it came to rest, not by its owner
//  - used again, the arm holds its open ball out at it on the palm, a beam draws it in, and it's stored; no ball's left
//  - so too with it behind: the upper body turns, the arm goes round to it, and after it hangs again
//  - thrown at a foe, the ball's knocked off it, and the pal comes out beside them to fight them
//  - held down it's one use: it doesn't go out and in
//  - saves pal_bar_1_held, _2_out, _3_beam, _4_foe, _5_behind .bmp
//  - run: bash bsh/tst.sh pal_bar
#define zox_tst_pb_slot 3
entity zox_tst_pb_pal = 0, zox_tst_pb_foe = 0;
int zox_tst_pb_stage = 0, zox_tst_pb_frames = 0;
double zox_tst_pb_time = 0;
byte zox_tst_pb_aims = 0;
byte zox_tst_pb_shots = 0, zox_tst_pb_beamed = 0, zox_tst_pb_knocked = 0;

static void zox_tst_pb_next(void) {
    zox_tst_pb_stage++;
    zox_tst_pb_frames = 0;
    zox_tst_pb_time = zox_current_time;
}

static void zox_tst_pb_shoot(byte bit, const char* name) {
    if (!((zox_tst_pb_shots >> bit) & 1) && !zox_screenshot_request[0]) {
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(name));
        zox_tst_pb_shots |= 1u << bit;
    }
}

static int zox_tst_pb_balls(ecs* world) {
    int count = 0;
    zox_each_begin(Zoxball);
        count += zox_valid(e);
    zox_each_end();
    return count;
}

// the arm's straight at the pal it beams in, its palm and its ball's mouth to it
static void zox_tst_pb_aimed(ecs* world, entity character, entity pal, const char* when) {
    const entity skeleton = get_skeleton(world, character);
    const entity hand = zox_get_link(world, skeleton, HandBoneLink), shoulder = zox_get_link(world, skeleton, ShoulderBoneLink);
    const float3 from = zox_getv(shoulder, Position3D), at = zox_getv(hand, Position3D);
    const float3 way = float3_normalize(float3_sub(zox_getv(pal, PalFrom), from));
    const float arm = float3_dot(float3_normalize(float3_sub(at, from)), way);
    const float palm = float3_dot(float4_rotate_float3(zox_getv(hand, Rotation3D), (float3) { 0, 0, 1 }), way);
    float mouth = -2, open = 0, off = 9;
    zox_each_begin(Zoxball);
        if (zox_has(e, ZoxballBeaming)) {
            mouth = float3_dot(float4_rotate_float3(zox_getv(e, Rotation3D), float3_up), way);
            open = zox_getv(e, ZoxballOpen);
            off = float3_distance(zox_getv(e, Position3D), at);
        }
    zox_each_end();
    zox_tst_check(arm > 0.95f, "%s, the arm's [%.2f] at it", when, arm);
    zox_tst_check(palm > 0.9f, "%s, the palm's [%.2f] at it", when, palm);
    zox_tst_check(mouth > 0.85f && open > 0.9f, "%s, the ball's [%.2f] at it, [%.2f] open", when, mouth, open);
    zox_tst_check(off < 0.25f, "%s, the ball's [%.2f] off the hand", when, off);
}

byte zox_tst_pal_bar_ready(ecs* world) {
    if (!zox_tst_pb_stage && !zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    zox_tst_progress(zox_tst_pb_stage * 10000 + zox_tst_pb_frames++);
    const entity player = zox_players[0], character = zox_tst_player_character(world);
    const entity pal = zox_tst_pb_pal, foe = zox_tst_pb_foe;
    const double t = zox_current_time - zox_tst_pb_time;
    if (zox_tst_pb_stage && t > 20) {
        zox_tst_check(0, "stuck at stage [%i], waiting for [%s]", zox_tst_pb_stage, zox_tst_waiting);
        return 1;
    }
    if (zox_tst_pb_stage) {
        zox_tst_pj_place(world, character, 0.5f, 0.5f);
    }
    if (zox_tst_pb_stage > 1 && zox_tst_pb_stage < 6 && zox_valid(foe)) {
        zox_tst_pj_place(world, foe, 6, 4.5f);      // off to the side of the first throw
    }
    switch (zox_tst_pb_stage) {
        case 0:
            zox_tst_pj_floor(world, character);
            zox_setv(zox_get_link(world, character, RealmLink), ClockTime, (0.5 - sun_day_start) * sun_day_length);
            zox_tst_pb_next();
            return 0;
        case 1: {
            zox_tst_waiting = "the floor";
            if (t < 2) {
                return 0;
            }
            const entity realm = zox_get_link(world, character, RealmLink);
            zox_tst_pb_pal = zox_tst_pj_slime(world, realm, 7, 3, 0.5f);
            zox_tst_pb_foe = zox_tst_pj_slime(world, realm, 21, 6, 4.5f);
            zox_tst_check(zox_valid(zox_tst_pb_pal) && zox_valid(zox_tst_pb_foe), "the realm has no slime");
            zox_tst_pb_next();
            return 0;
        }
        case 2: {
            zox_tst_waiting = "a pal";
            zox_remove(pal, Coward);
            zox_remove(foe, Coward);
            if (t < 2) {
                return 0;
            }
            zox_tst_check(pal_own(world, player, pal), "it can't be owned");
            pal_hold(world, pal);
            zox_remove(pal, PalCaptive);
            pal_put_away(world, pal);
            const entity slot = pal_bar_slot(world, character, zox_tst_pb_slot);
            zox_tst_check(slot, "the bar has no slot [%i]", zox_tst_pb_slot);
            zox_set_link(world, slot, DataLink, pal);
            zox_add(slot, DataDirty);
            zox_setv(character, ActionIndex, zox_tst_pb_slot);
            zox_tst_pb_next();
            return 0;
        }
        case 3: {
            zox_tst_waiting = "its ball in the hand";
            const entity skeleton = get_skeleton(world, character);
            const entity hand = zox_valid(skeleton) ? zox_get_link(world, skeleton, HandBoneLink) : 0;
            zox_tst_pj_face(world, character, zox_tst_pj_at(world, 8, 0.5f, pal));
            if (t < 1.5 || !zox_valid(hand) || !zox_valid(zox_get_child_by_id(world, hand, zox_id(HeldAction)))) {
                return 0;
            }
            zox_tst_check(zox_getv(character, ActiveAction) == pal, "the pal isn't the picked action");
            zox_tst_check(pal_slot_of(world, character, pal) == zox_tst_pb_slot + 1, "it's in slot [%i]", pal_slot_of(world, character, pal));
            zox_tst_pb_shoot(0, "pal_bar_1_held.bmp");
            zox_setv(character, RaycastAim, zox_tst_pj_at(world, 8, 0.5f, pal));
            zox_setv(character, TriggerActionA, zox_dirty_trigger);
            zox_tst_pb_next();
            return 0;
        }
        case 4: {
            zox_tst_waiting = "it out where its ball landed";
            if (t < 1.6 && zox_tst_pb_frames % 10 == 0) {
                zox_setv(character, TriggerActionA, zox_dirty_trigger);     // held down
            }
            if (!zox_tst_pj_landed(world, pal) || t < 2.6) {
                return 0;
            }
            const float off = float3_distance(zox_getv(pal, PalSpot), zox_tst_pj_at(world, 8, 0.5f, pal));
            const float by = float3_distance(zox_getv(pal, PalSpot), zox_getv(character, Position3D));
            zox_tst_check(off < 2.2f && off < by, "it came out [%.1f] from where it was thrown, [%.1f] from its owner", off, by);
            zox_tst_check(!zox_is_disabled(pal) && zox_has(pal, PalSummoned), "held down, it went in again");
            zox_tst_pb_shoot(1, "pal_bar_2_out.bmp");
            zox_setv(character, TriggerActionA, zox_dirty_trigger);
            zox_tst_pb_next();
            return 0;
        }
        case 5:
            zox_tst_waiting = "it beamed back in";
            if (zox_has(pal, PalRecalled)) {
                zox_tst_pb_beamed = 1;
                if (zox_getv(pal, PalRecalled) > 0.15f && !(zox_tst_pb_aims & 1)) {
                    zox_tst_pb_aims |= 1;
                    zox_tst_pb_aimed(world, character, pal, "ahead");
                    zox_tst_pb_shoot(2, "pal_bar_3_beam.bmp");
                }
            }
            if (!zox_is_disabled(pal) || zox_tst_pb_balls(world) || t < 2) {
                return 0;
            }
            zox_tst_check(zox_tst_pb_beamed, "it was never drawn in");
            zox_tst_check(!zox_has(pal, PalSummoned) && !pals_out(world, player), "it's out still");
            zox_tst_check(looking_at(world, character) != pal, "its owner still looks at it");
            zox_tst_pb_next();
            return 0;
        case 6:
            zox_tst_waiting = "the foe hit, it out beside them";
            if (zox_tst_pb_frames < 3) {
                zox_tst_pj_place(world, foe, 6, 0.5f);
                return 0;
            }
            if (zox_tst_pb_frames == 4) {
                zox_tst_pj_face(world, character, zox_getv(foe, Position3D));
                zox_setv(character, RaycastAim, zox_getv(foe, Position3D));
                zox_setv(character, TriggerActionA, zox_dirty_trigger);
            }
            if (!zox_tst_pb_knocked) {
                zox_tst_pj_place(world, foe, 6, 0.5f);
                zox_each_begin(Zoxball);
                    zox_tst_pb_knocked |= zox_get_link(world, e, ZoxballFoe) == foe;
                zox_each_end();
            }
            if (!zox_tst_pj_landed(world, pal)) {
                return 0;
            }
            if (zox_get_link(world, pal, AttackerLink) != foe || zox_getv(pal, CombatState) == zox_combat_peace) {
                return 0;
            }
            zox_tst_check(zox_tst_pb_knocked, "the ball never hit the foe");
            const float beside = float3_distance(zox_getv(pal, PalSpot), zox_tst_pj_at(world, 6, 0.5f, pal));
            zox_tst_check(beside < 2.5f, "it came out [%.1f] from the foe", beside);
            zox_tst_pb_shoot(3, "pal_bar_4_foe.bmp");
            zox_tst_pb_next();
            return 0;
        case 7: {
            zox_tst_waiting = "it beamed in from behind";
            if (zox_screenshot_request[0]) {
                return 0;
            }
            // ahead's 2.6 radians round from it, so it's behind the shoulder
            const float3 to = float3_sub(zox_getv(pal, Position3D), zox_getv(character, Position3D));
            if (!zox_has(pal, PalRecalled)) {
                const float round = atan2f(to.x, to.z) + 2.6f;
                zox_tst_pj_face(world, character, float3_add(zox_getv(character, Position3D), (float3) { sinf(round) * 5, 0, cosf(round) * 5 }));
            }
            if (zox_tst_pb_frames == 1 && zox_valid(foe)) {
                zox_delete(foe);
            }
            if (t < 1.5) {
                return 0;
            }
            if (!(zox_tst_pb_aims & 2)) {
                zox_tst_pb_aims |= 2;
                zox_setv(character, TriggerActionA, zox_dirty_trigger);
            }
            if (zox_has(pal, PalRecalled) && zox_getv(pal, PalRecalled) > 0.15f && !(zox_tst_pb_aims & 4)) {
                zox_tst_pb_aims |= 4;
                zox_tst_pb_aimed(world, character, pal, "behind");
                zox_tst_pb_shoot(4, "pal_bar_5_behind.bmp");
            }
            if (!zox_is_disabled(pal) || zox_tst_pb_balls(world) || t < 6) {
                return 0;
            }
            const entity skeleton = get_skeleton(world, character);
            zox_tst_check(zox_tst_pb_aims == 7, "from behind it was never beamed");
            zox_tst_check(!zox_getv(skeleton, PalmBlend) && !zox_getv(skeleton, SpineTwist), "after it, the arm's still out");
            zox_tst_pb_next();
            return 0;
        }
        case 8:
            return zox_screenshot_request[0] == 0;
    }
    return 1;
}

void zox_tst_pal_bar_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_pb_stage == 8, "it stopped at stage [%i]", zox_tst_pb_stage);
}
