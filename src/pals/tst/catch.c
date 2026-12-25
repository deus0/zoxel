// tst: zoxball_catch, a ball thrown at a character on a floor (collisions/tst/frame.c's terrain), no game or body
//  - it flies in an arc, hits, holds it: off and out of the world, no other ball can have it
//  - one that doesn't hold bursts: the same character's back where it stood, whole, at its thrower
//  - one that holds is no one's till it's picked up as they come by: then the ball's gone, the character theirs, still itself,
//    and knows its kind of ball
//  - one left lying shakes, then lets it go: where it stood, no one's, no one's foe
//  - a player isn't caught, the ball knocks off
//  - a stack of four: one less each throw, gone with its last
//  - the rolls are the test's (ZoxballHolds), what the chance is: tst capture_chance
//  - each stage waits on what the ball or character is, never on time; on a clock of its own (zox_tst_step), the same
//    frames every run
//  - run: bash bsh/tst.sh zoxball_catch
entity zox_tst_zc_terrain = 0, zox_tst_zc_thrower = 0, zox_tst_zc_target = 0, zox_tst_zc_balls = 0;
int zox_tst_zc_stage = 0, zox_tst_zc_frames = 0;
byte zox_tst_zc_shook = 0, zox_tst_zc_thrown = 0;      // this stage's
double zox_tst_zc_time = 0;     // its stage's start
float zox_tst_zc_arc = 0;       // the most it rose over a straight line to its target
const float3 zox_tst_zc_spot = { 6, 2.5f, 3 }, zox_tst_zc_hand = { 1.5f, 2.85f, 3 };

static byte zox_tst_zc_solid(const int3 b) {
    return b.y < 4;
}

static entity zox_tst_zc_ball(ecs* world) {
    entity ball = 0;
    zox_each_begin(Zoxball);
        ball = e;
    zox_each_end();
    return ball;
}

static void zox_tst_zc_next(void) {
    zox_tst_zc_stage++;
    zox_tst_zc_frames = 0;
    zox_tst_zc_thrown = 0;
    zox_tst_zc_time = zox_current_time;
}

static entity zox_tst_zc_character(ecs* world, float3 position) {
    const entity e = zox_tst_combat_character(world, position, 10);
    zox_setv(e, Scale1, 1);
    zox_link(world, e, TerrainLink, zox_tst_zc_terrain);
    set_ZoxName(world, e, "bob");
    return e;
}

// what's the same whoever holds it: its health, its name, its place
static void zox_tst_zc_same(ecs* world, const char* when) {
    const entity e = zox_tst_zc_target;
    zox_tst_check(zox_valid(e) && zox_tst_combat_health(world, e) == 4, "%s its health is [%.1f], not 4", when, zox_tst_combat_health(world, e));
    zox_tst_check(zox_valid(e) && !strcmp(zox_getv(e, ZoxName), "bob"), "%s its name isn't its own", when);
}

// one thrown at the target, worn down to 4 of its health, once the stack's ready to
static void zox_tst_zc_throw(ecs* world, entity target) {
    const entity balls = zox_tst_zc_balls, health = zox_get_child_by_id(world, target, zox_id(StatHealth));
    if (zox_tst_zc_thrown || !zox_valid(health) || !zox_valid(balls) || (zox_has(balls, CooldownAt) && zox_getv(balls, CooldownAt))) {
        return;
    }
    zox_tst_zc_thrown = 1;
    zox_setv(health, StatValue, 4);
    zox_setv(balls, ActivateBegin, zox_dirty_trigger);
}

byte zox_tst_zoxball_catch_ready(ecs* world) {
    zox_tst_progress(zox_tst_zc_stage * 10000 + ++zox_tst_zc_frames);
    const entity target = zox_tst_zc_target, ball = zox_tst_zc_ball(world);
    if (zox_tst_zc_stage && zox_current_time - zox_tst_zc_time > 12) {
        zox_tst_check(0, "stuck at stage [%i]", zox_tst_zc_stage);
        return 1;
    }
    switch (zox_tst_zc_stage) {
        case 0: {
            zox_tst_step(1.0 / 60);
            const int3 chunks[] = { { 0, 0, 0 } };
            zox_tst_zc_terrain = zox_tst_tc_spawn_terrain(world, chunks, 1, zox_tst_zc_solid);
            zox_tst_zc_thrower = zox_tst_zc_character(world, (float3) { 1.5f, 2.5f, 3 });
            zox_setv(zox_tst_zc_thrower, RaycastAim, zox_tst_zc_spot);
            zox_tst_zc_target = zox_tst_zc_character(world, zox_tst_zc_spot);
            zox_tst_zc_balls = spawn_user_item(world, zox_tst_zc_thrower, prefab_item_zoxball);
            zox_setv(zox_tst_zc_balls, Quantity, 4);
            zox_setv(zox_tst_zc_balls, CooldownTime, 0.05f);
            zox_tst_zc_next();
            return 0;
        }
        case 1:
        case 6:
            zox_tst_waiting = "a throw";
            zox_tst_zc_throw(world, target);
            if (ball && zox_has(ball, ZoxballFlying)) {
                zox_tst_zc_arc = 0;
                const byte left = zox_tst_zc_stage == 1 ? 3 : 2;
                zox_tst_check(get_item_quantity(world, zox_tst_zc_balls) == left, "[%i] balls left, not [%i]", get_item_quantity(world, zox_tst_zc_balls), left);
                zox_tst_zc_next();
            }
            return 0;
        case 2:
        case 7:
            zox_tst_waiting = "the ball to hit";
            if (ball && zox_has(ball, ZoxballFlying)) {
                const float3 at = zox_getv(ball, Position3D), from = zox_tst_zc_hand;
                const float part = (at.x - from.x) / (zox_tst_zc_spot.x - from.x);
                zox_tst_zc_arc = fmaxf(zox_tst_zc_arc, at.y - (from.y + (zox_tst_zc_spot.y - from.y) * part));
            }
            if (ball && zox_has(ball, ZoxballCatching)) {
                zox_tst_check(zox_tst_zc_arc > 0.1f, "it didn't arc, [%.2f] over a straight line", zox_tst_zc_arc);
                zox_tst_check(zox_get_link(world, ball, ZoxballCaptive) == target, "it doesn't have who it hit");
                zox_tst_check(zox_has(target, PalCaptive) && zox_has(target, DisableMovement), "who it hit isn't held");
                zox_tst_check(capture_refusal(world, target) != NULL, "another ball could catch it too");
                zox_tst_zc_next();
            } else if (!ball || zox_has(ball, ZoxballMissed)) {
                zox_tst_check(0, "it missed");
                return 1;
            }
            return 0;
        case 3:
        case 8:
            zox_tst_waiting = "the ball to settle";
            if (ball && zox_has(ball, ZoxballDeciding)) {
                zox_tst_check(zox_is_disabled(target), "it isn't away in the ball");
                zox_tst_check(zox_getv(ball, Position3D).y < 2 + zoxball_radius * 1.3f, "the ball isn't on the floor, [%.2f]", zox_getv(ball, Position3D).y);
                zox_tst_zc_same(world, "in the ball");
                zox_setm(ball, ZoxballHolds, zox_tst_zc_stage == 3 ? 1 : zoxball_wobbles);
                zox_tst_zc_next();
            }
            return 0;
        case 4:
            zox_tst_waiting = "it to burst";
            if (ball) {
                zox_tst_check(!zox_has(ball, ZoxballSealed), "a ball that holds one wobble caught it");
                return 0;
            }
            zox_tst_zc_next();
            return 0;
        case 5:
            zox_tst_waiting = "it to land";
            if (zox_is_disabled(target) || zox_has(target, PalReleased)) {
                return 0;
            }
            zox_tst_check(float3_distance(zox_getv(target, Position3D), zox_tst_zc_spot) < 0.05f, "it landed [%.2f] from where it stood", float3_distance(zox_getv(target, Position3D), zox_tst_zc_spot));
            zox_tst_check(zox_getv(target, Scale1) == 1, "it's [%.2f] its size", zox_getv(target, Scale1));
            zox_tst_check(!zox_has(target, PalCaptive) && !zox_has(target, DisableMovement) && !zox_has(target, NoClip), "it's still held");
            zox_tst_check(!zox_is_linked_any(world, target, PalOwner), "it's owned");
            zox_tst_check(zox_get_link(world, target, AttackerLink) == zox_tst_zc_thrower, "it doesn't know who threw it");
            zox_tst_check(capture_refusal(world, target) == NULL, "it can't be tried again: %s", capture_refusal(world, target));
            zox_tst_zc_same(world, "out again");
            zox_tst_zc_next();
            return 0;
        case 9:
            zox_tst_waiting = "it to be caught";
            if (ball && zox_has(ball, ZoxballSealed)) {
                zox_tst_check(!zox_is_linked_any(world, target, PalOwner), "it's owned before it's picked up");
                zox_tst_check(zox_is_disabled(target) && zox_has(target, PalCaptive), "it isn't in the ball");
                zox_tst_check(capture_refusal(world, target) != NULL, "it could be caught again");
                zox_tst_zc_next();
            }
            return 0;
        case 10:
            zox_tst_waiting = "the ball left lying";
            if (zox_getv(ball, ZoxballTime) <= zoxball_seal_time) {
                zox_setm(ball, ZoxballTime, zoxball_seal_time);     // seen long enough: it can be picked up from the next frame
                return 0;
            }
            zox_tst_check(!zox_has(ball, ZoxballCollecting), "it's picked up from across the room");
            zox_setv(zox_tst_zc_thrower, Position3D, float3_add(zox_getv(ball, Position3D), (float3) { 0.8f, 0.4f, 0 }));
            zox_tst_zc_next();
            return 0;
        case 11:
            zox_tst_waiting = "the ball picked up";
            if (ball) {
                return 0;
            }
            zox_tst_check(zox_valid(target) && zox_get_link(world, target, PalOwner) == zox_tst_zc_thrower, "it went with the ball");
            zox_tst_zc_same(world, "collected");
            zox_tst_check(!zox_has(target, PalCaptive), "collected, it's still held");
            zox_tst_check(pal_ball_key(world, prefab_item_zoxball) && zox_getv(target, PalBall) == pal_ball_key(world, prefab_item_zoxball), "it doesn't know its ball");
            // a player next
            zox_setv(zox_tst_zc_thrower, Position3D, ((float3) { 1.5f, 2.5f, 3 }));
            zox_tst_zc_target = zox_tst_zc_character(world, zox_tst_zc_spot);
            zox_add(zox_tst_zc_target, PlayerCharacter);
            zox_tst_zc_next();
            return 0;
        case 12:
            zox_tst_waiting = "a ball to knock off a player";
            zox_tst_zc_throw(world, target);
            if (!ball || !zox_has(ball, ZoxballMissed)) {
                zox_tst_check(!zox_has(target, PalCaptive), "a player was caught");
                return 0;
            }
            zox_tst_check(!zox_has(target, PalCaptive) && zox_getv(ball, Velocity3D).x < 0, "the ball didn't knock off a player");
            zox_tst_zc_next();
            return 0;
        case 13:
            zox_tst_waiting = "the miss to fizzle";
            if (ball) {
                return 0;
            }
            zox_delete(target);
            zox_tst_zc_target = zox_tst_zc_character(world, zox_tst_zc_spot);
            zox_tst_zc_next();
            return 0;
        case 14:
            zox_tst_waiting = "one caught and left";
            zox_tst_zc_throw(world, target);
            if (ball && zox_has(ball, ZoxballDeciding) && zox_getv(ball, ZoxballTime) < 0.2f) {
                zox_setm(ball, ZoxballHolds, zoxball_wobbles);
            }
            if (ball && zox_has(ball, ZoxballSealed)) {
                zox_setm(ball, ZoxballTime, zoxball_free_time - zoxball_free_warn - 0.5f);      // most of its time gone
                zox_tst_zc_next();
            }
            return 0;
        case 15:
            zox_tst_waiting = "it let go";
            if (ball) {
                const byte warns = zox_getv(ball, ZoxballTime) > zoxball_free_time - zoxball_free_warn;
                zox_tst_check(warns || !zox_getv(ball, ZoxballOpen), "it shakes too soon");
                zox_tst_zc_shook |= warns && zox_getv(ball, ZoxballOpen) > 0.05f;
                zox_tst_check(zox_is_disabled(target), "it's out before its ball's open");
                return 0;
            }
            if (zox_is_disabled(target) || zox_has(target, PalReleased)) {
                return 0;
            }
            zox_tst_check(zox_tst_zc_shook, "its ball gave no warning");
            zox_tst_check(float3_distance(zox_getv(target, Position3D), zox_tst_zc_spot) < 0.05f, "let go it's [%.2f] from where it stood", float3_distance(zox_getv(target, Position3D), zox_tst_zc_spot));
            zox_tst_check(!zox_is_linked_any(world, target, PalOwner) && !zox_has(target, PalCaptive) && !zox_has(target, NpcKept), "let go, it isn't wild");
            zox_tst_check(!zox_get_link(world, target, AttackerLink), "let go, it's after someone");
            zox_tst_check(capture_refusal(world, target) == NULL, "let go, it can't be caught again: %s", capture_refusal(world, target));
            zox_tst_zc_same(world, "let go");
            zox_tst_check(!zox_valid(zox_tst_zc_balls), "its last thrown, there's a stack yet");
            zox_tst_zc_next();
            return 1;
        default:
            return 1;
    }
}

void zox_tst_zoxball_catch_check(ecs* world) {
    zox_tst_check(zox_tst_zc_stage == 16, "it stopped at stage [%i]", zox_tst_zc_stage);
    zox_tst_check(!zox_tst_zc_ball(world), "a ball is left");
}
