// tst: pals_journey, a pal's whole way, played: a new game, left to the menu and continued twice
//  - a slime worn down is thrown a zoxball, held and picked up: the player's pal, still itself (zox_tst_pj_same)
//  - summoned it comes out by them and follows them across the floor; a foe on them it fights, and it can't be hurt by
//    them; dismissed it's put away
//  - left and continued it's there again, stored, the same character of the same ID; summoned, and left while out, it
//    comes out by itself the next time
//  - a villager's theirs too, of bones and worn things: through both continues it's the same, stored all along
//  - in the action bar it's in the same slot after each
//  - saves pals_1_out, _2_follow, _3_fight, _4_again .bmp
//  - run: bash bsh/tst.sh pals_journey
typedef struct {
    ulong id;
    lint seed;
    char name[64], kind[64], ball[64];      // the kind of ball it's in
    float level, most;
    int stats, skills, items, worn, parts;
    float attributes;
    byte model;
} zox_tst_pj_self;
int zox_tst_pj_stage = 0, zox_tst_pj_frames = 0;
double zox_tst_pj_time = 0;
entity zox_tst_pj_person = 0, zox_tst_pj_pal = 0, zox_tst_pj_foe = 0, zox_tst_pj_balls = 0;
char zox_tst_pj_ball[64];
zox_tst_pj_self zox_tst_pj_was, zox_tst_pj_person_was;
int3 zox_tst_pj_feet;
byte zox_tst_pj_person_out = 0;
byte zox_tst_pj_fought = 0, zox_tst_pj_shots = 0;
float zox_tst_pj_foe_health = 0;

static void zox_tst_pj_next(void) {
    zox_tst_pj_stage++;
    zox_tst_pj_frames = 0;
    zox_tst_pj_time = zox_current_time;
}

static void zox_tst_pj_shoot(byte bit, const char* name) {
    if ((zox_tst_pj_shots >> bit) & 1 || zox_screenshot_request[0]) {
        return;
    }
    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(name));
    zox_tst_pj_shots |= 1u << bit;
}

static int zox_tst_pj_count(ecs* world, entity e, entity id) {
    entity_array_d* children = zox_children_collect(world, e, id);
    const int count = (int) children->size;
    dispose_entity_array_d(children);
    return count;
}

static zox_tst_pj_self zox_tst_pj_look(ecs* world, entity e) {
    zox_tst_pj_self self = { 0 };
    const entity health = pal_health(world, e), soul = zox_get_child_by_id(world, e, zox_id(StatSoul));
    const entity kind = zox_getp(world, e), model = zox_get_link(world, e, ModelLink);
    self.id = zox_has(e, ID) ? zox_getv(e, ID) : 0;
    self.seed = zox_getv(e, Seed);
    pal_name(world, e, self.name, sizeof(self.name));
    snprintf(self.kind, sizeof(self.kind), "%s", kind && zox_get_name(kind) ? zox_get_name(kind) : "none");
    const entity ball = zox_get_link(world, e, ActionHeld);
    snprintf(self.ball, sizeof(self.ball), "%s", zox_valid(ball) ? zox_get_name(ball) : "none");
    self.level = zox_valid(soul) ? zox_getv(soul, StatValue) : -1;
    self.most = zox_valid(health) ? zox_getv(health, StatValueMax) : -1;
    entity_array_d* stats = zox_children_collect(world, e, zox_id(Stat));      // each its kind's (its prefab's in it)
    for (size_t i = 0; i < stats->size; i++) {
        const entity base = zox_getp(world, stats->data[i]);
        self.attributes += zox_has(stats->data[i], StatAttribute) || zox_has(stats->data[i], StatBase) ? zox_getv(stats->data[i], StatValue) : 0;     // its gear's in them
        self.stats += base && kind && zox_get_parent(world, base) == kind;
    }
    dispose_entity_array_d(stats);
    self.skills = zox_tst_pj_count(world, e, zox_id(Skill));
    entity_array_d* items = zox_children_collect(world, e, zox_id(Item));      // its body's parts aside: made with the body
    for (size_t i = 0; i < items->size; i++) {
        self.items += !zox_is_linked_any(world, items->data[i], PartDefinitionLink);
        self.worn += zox_has(items->data[i], Equipped);
    }
    dispose_entity_array_d(items);
    const entity skeleton = get_skeleton(world, e);
    self.parts = zox_valid(skeleton) ? zox_tst_pj_count(world, skeleton, zox_id(Bone)) : 0;
    self.model = zox_valid(model) != 0;
    return self;
}

static void zox_tst_pj_same_as(ecs* world, entity e, const zox_tst_pj_self was, const char* when) {
    const zox_tst_pj_self is = zox_tst_pj_look(world, e);
    zox_tst_check(is.id && is.id == was.id, "%s its ID is [%llu], not [%llu]", when, (unsigned long long) is.id, (unsigned long long) was.id);
    zox_tst_check(is.seed == was.seed, "%s its seed is another", when);
    zox_tst_check(!strcmp(is.name, was.name) && !strcmp(is.kind, was.kind), "%s it's [%s] a [%s], not [%s] a [%s]", when, is.name, is.kind, was.name, was.kind);
    zox_tst_check(!strcmp(is.ball, was.ball), "%s its ball's a [%s], not a [%s]", when, is.ball, was.ball);
    zox_tst_check(is.level >= was.level && is.most >= was.most, "%s its level is [%.0f] of health [%.1f], not [%.0f] of [%.1f]", when, is.level, is.most, was.level, was.most);
    zox_tst_check(is.stats && is.stats == zox_tst_pj_count(world, e, zox_id(Stat)), "%s only [%i] of its stats are its kind's", when, is.stats);
    zox_tst_check(is.stats == was.stats && is.skills == was.skills, "%s it has [%i] stats, [%i] skills, not [%i], [%i]", when, is.stats, is.skills, was.stats, was.skills);
    zox_tst_check(is.items == was.items && (zox_is_disabled(e) || is.parts == was.parts), "%s it has [%i] items, [%i] bones, not [%i], [%i]", when, is.items, is.parts, was.items, was.parts);
    zox_tst_check(is.worn == was.worn, "%s it wears [%i], not [%i]", when, is.worn, was.worn);
    zox_tst_check(fabsf(is.attributes - was.attributes) < 0.01f || is.level > was.level, "%s its attributes come to [%.2f], not [%.2f]", when, is.attributes, was.attributes);
    zox_tst_check(is.model == was.model, "%s it has no model", when);
}

static void zox_tst_pj_same(ecs* world, entity e, const char* when) {
    zox_tst_pj_same_as(world, e, zox_tst_pj_was, when);
}

#define zox_tst_pj_lag (pal_follow_distance + 2)      // metres from its owner, and it's following

static float3 zox_tst_pj_at(ecs* world, float x, float z, entity e) {
    const float scale = zox_getv(local_terrain, BlockScale);
    const int3 f = zox_tst_pj_feet;
    return (float3) { (f.x + x) * scale, (f.y + 0.02f) * scale + zox_getv(e, Bounds3D).y, (f.z + z) * scale };
}

static void zox_tst_pj_place(ecs* world, entity e, float x, float z) {
    zox_setv(e, Position3D, zox_tst_pj_at(world, x, z, e));
    zox_setv(e, Velocity3D, float3_zero);
}

// the first solid block of the realm
static byte zox_tst_pj_block(ecs* world, entity character) {
    const BlockLinks* blocks = zox_get(zox_get_link(world, character, RealmLink), BlockLinks);
    for (int i = 0; i < blocks->length; i++) {
        const entity b = blocks->value[i];
        if (zox_valid(b) && !zox_has(b, BlockVox) && !zox_has(b, BlockFiller) && zox_has(b, BlockCollider) && zox_getv(b, BlockCollider) == zox_block_solid) {
            return i + 1;
        }
    }
    return 0;
}

static void zox_tst_pj_floor(ecs* world, entity character) {
    const float scale = zox_getv(local_terrain, BlockScale);
    const float3 at = zox_getv(character, Position3D);
    zox_tst_pj_feet = real_position_to_block_position((float3) { at.x, at.y - zox_getv(character, Bounds3D).y + scale * 0.5f, at.z }, scale);
    const byte kind = zox_tst_pj_block(world, character);
    for (int x = -8; x <= 14; x++) for (int z = -8; z <= 8; z++) for (int y = -1; y < 8; y++) {
        const int3 f = zox_tst_pj_feet;
        terrain_queue_voxel(world, local_terrain, (int3) { f.x + x, f.y + y, f.z + z }, y < 0 ? kind : 0, 0);
    }
}

static entity zox_tst_pj_slime(ecs* world, entity realm, lint seed, float x, float z) {
    entity meta = 0;
    zox_each_link(world, realm, CharacterLinks, kind) {
        if (!meta && zox_has(kind, CharacterSlime)) {
            meta = kind;
        }
    }
    const float scale = zox_getv(local_terrain, BlockScale);
    const int3 f = zox_tst_pj_feet;
    return meta ? spawn_character3_npc(world, meta, realm, local_terrain, seed, 0, 0,
        (float3) { (f.x + x) * scale, (f.y + 1.2f) * scale, (f.z + z) * scale }, quaternion_identity, NULL) : 0;
}

static void zox_tst_pj_face(ecs* world, entity character, float3 target) {
    const entity camera = zox_get_link(world, character, CameraLink);
    const float3 way = float3_normalize(float3_sub(target, zox_getv(camera, Position3D)));
    zox_setv(character, Rotation3D, quaternion_from_axis_angle(float3_up, atan2f(way.x, way.z)));
    zox_setv(camera, LocalRotation3D, euler_to_quaternion((float3) { asinf(way.y), is_camera_positive_z ? M_PI : 0, 0 }));
}

// the player's nth pal, of count
static entity zox_tst_pj_mine(ecs* world, entity player, uint count, uint n, const char* when) {
    entity_array_d* pals = pals_collect(world, player);
    const entity pal = n < pals->size ? pals->data[n] : 0;
    zox_tst_check(pals->size == count, "%s the player has [%i] pals, not [%i]", when, (int) pals->size, (int) count);
    dispose_entity_array_d(pals);
    return pal;
}

static void zox_tst_pj_person_same(ecs* world, entity player, const char* when) {
    const entity e = zox_tst_pj_mine(world, player, 2, 1, when);
    if (zox_valid(e)) {
        zox_tst_check(zox_is_disabled(e), "%s the villager's out", when);
        zox_tst_pj_same_as(world, e, zox_tst_pj_person_was, when);
    }
}

static byte zox_tst_pj_landed(ecs* world, entity pal) {
    return zox_valid(pal) && !zox_is_disabled(pal) && zox_has(pal, PalSummoned) && !zox_has(pal, PalReleased);
}

void zox_tst_pals_journey_setup() {
    zox_tst_load_games_setup();
    disable_npcs = 1;
    disable_skill_costs = 1;
}

byte zox_tst_pals_journey_ready(ecs* world) {
    const entity player = zox_players[0], character = zox_get_link(world, player, CharacterLink), pal = zox_tst_pj_pal;
    const double t = zox_current_time - zox_tst_pj_time;
    zox_tst_progress(zox_tst_pj_stage * 10000 + zox_tst_pj_frames++);
    if (zox_tst_pj_stage && t > 45) {
        zox_tst_check(0, "stuck at stage [%i], waiting for [%s]", zox_tst_pj_stage, zox_tst_waiting);
        const entity both[] = { pal, zox_tst_pj_foe };
        for (byte i = 0; i < 2; i++) {
            const entity e = both[i];
            if (zox_valid(e) && zox_has(e, CombatState)) {
                const float3 at = zox_getv(e, Position3D);
                zox_log("[tst] %s: combat [%i] behaviour [%i] attacker [%s] ally [%s] health [%.1f] locks [%i] at [%.1f %.1f %.1f]", i ? "foe" : "pal",
                    zox_getv(e, CombatState), zox_getv(e, Behaviour), zox_getn(zox_get_link(world, e, AttackerLink)), zox_getn(zox_get_link(world, e, AllyLink)),
                    zox_getv(pal_health(world, e), StatValue), zox_has(e, MovementLocks) ? zox_getv(e, MovementLocks) : 0, at.x, at.y, at.z);
            }
        }
        return 1;
    }
    switch (zox_tst_pj_stage) {
        case 0:
            if (!zox_tst_continue_game_ready(world) || !zox_valid(character) || !zox_has(character, SaveJournal)) {
                return 0;
            }
            zox_tst_pj_floor(world, character);
            zox_setv(zox_get_link(world, character, RealmLink), ClockTime, (0.5 - sun_day_start) * sun_day_length);
            zox_tst_pj_next();
            return 0;
        case 1: {
            zox_tst_waiting = "the floor";
            zox_tst_pj_place(world, character, 0.5f, 0.5f);
            if (t < 2) {
                return 0;
            }
            const entity realm = zox_get_link(world, character, RealmLink);
            entity_array_d* dropped = zox_each_collect(world, zox_id(Pickup));      // what was dug up for the floor
            for (size_t i = 0; i < dropped->size; i++) {
                zox_delete(dropped->data[i]);
            }
            dispose_entity_array_d(dropped);
            zox_tst_check(!pals_out(world, player), "a new player has a pal out");
            // the best kind, which the pal's in from then
            entity best = 0;
            entity_array_d* kinds = zox_children_collect(world, realm, zox_id(ItemZoxball));
            for (size_t i = 0; i < kinds->size; i++) {
                best = !best || zox_getv(kinds->data[i], ZoxballPower) > zox_getv(best, ZoxballPower) ? kinds->data[i] : best;
            }
            zox_tst_check(kinds->size > 1, "the realm has [%i] kinds of ball", (int) kinds->size);
            dispose_entity_array_d(kinds);
            snprintf(zox_tst_pj_ball, sizeof(zox_tst_pj_ball), "%s", zox_get_name(best));
            zox_tst_pj_balls = spawn_user_item(world, character, best);
            zox_tst_pj_pal = zox_tst_pj_slime(world, realm, 7, 5, 0.5f);
            zox_tst_check(zox_valid(zox_tst_pj_pal), "the realm has no slime");
            if (!zox_valid(zox_tst_pj_pal)) {
                return 1;
            }
            zox_tst_pj_next();
            return 0;
        }
        case 2:
            zox_tst_waiting = "the slime to throw at";
            zox_tst_pj_place(world, character, 0.5f, 0.5f);
            zox_tst_pj_place(world, pal, 5, 0.5f);
            zox_remove(pal, Coward);        // some are
            if (t < 2) {
                return 0;
            }
            zox_tst_check(!zox_has(pal, NpcKept), "a wild one's kept");
            zox_setv(pal_health(world, pal), StatValue, 1);
            zox_setv(character, RaycastAim, zox_getv(pal, Position3D));
            zox_setv(zox_tst_pj_balls, ActivateBegin, zox_dirty_trigger);
            zox_tst_pj_next();
            return 0;
        case 3: {
            zox_tst_waiting = "it caught and picked up";
            entity ball = 0;
            zox_each_begin(Zoxball);
                ball = e;
            zox_each_end();
            if (ball ? (zox_has(ball, ZoxballInHand) || zox_has(ball, ZoxballFlying)) : t < 1) {
                zox_tst_pj_place(world, pal, 5, 0.5f);     // where the ball was aimed, it comes at who throws
            }
            if (ball && zox_has(ball, ZoxballMissed)) {
                zox_tst_check(0, "the ball missed");
                return 1;
            }
            if (ball && zox_has(ball, ZoxballDeciding) && zox_getv(ball, ZoxballTime) < 0.2f) {
                zox_setm(ball, ZoxballHolds, zoxball_wobbles);
            }
            if (ball && zox_has(ball, ZoxballSealed)) {
                zox_tst_check(pal_summon_refusal(world, player, pal) != NULL, "it comes out of a ball no one's picked up");
                zox_setv(character, Position3D, float3_add(zox_getv(ball, Position3D), (float3) { -0.8f, zox_getv(character, Bounds3D).y, 0 }));
            }
            if (ball || t < 1) {
                return 0;
            }
            zox_tst_check(zox_tst_pj_mine(world, player, 1, 0, "having caught it,") == pal, "it isn't who was caught");
            zox_tst_check(zox_is_disabled(pal), "it isn't away");
            zox_tst_check(zox_has(pal, SaveJournal), "it has no journal");
            zox_tst_pj_was = zox_tst_pj_look(world, pal);
            zox_tst_check(!strcmp(zox_tst_pj_was.ball, zox_tst_pj_ball), "caught in a [%s], its ball's a [%s]", zox_tst_pj_ball, zox_tst_pj_was.ball);
            zox_tst_check(!pal_own(world, player, pal), "it's owned twice");
            const char* why = pal_summon(world, player, pal);
            zox_tst_check(!why, "it doesn't come out: %s", why);
            zox_tst_pj_next();
            return 0;
        }
        case 4: {
            zox_tst_waiting = "it out";
            zox_tst_pj_face(world, character, zox_getv(pal, Position3D));
            if (zox_tst_pj_frames == 2) {
                zox_tst_check(pal_summon(world, player, pal) != NULL, "it's summoned twice");
            }
            if (!zox_tst_pj_landed(world, pal) || t < 1.5) {
                return 0;
            }
            zox_tst_pj_same(world, pal, "out");
            zox_tst_check(float3_distance(zox_getv(pal, Position3D), zox_getv(character, Position3D)) < 4, "it isn't by its owner");
            zox_tst_pj_shoot(0, "pals_1_out.bmp");
            zox_tst_pj_place(world, character, -6, 0.5f);
            // its owner's away from it now, further than it may lag
            const float left = float3_distance(zox_getv(pal, Position3D), zox_tst_pj_at(world, -6, 0.5f, character));
            zox_log("[tst] [metric] pals_journey left behind by [%.1f]m, follows within [%.1f]m", left, zox_tst_pj_lag);
            zox_tst_check(left > zox_tst_pj_lag, "it's [%.1f] from its owner before it follows", left);
            zox_tst_pj_next();
            return 0;
        }
        case 5: {
            zox_tst_waiting = "it to follow";
            zox_tst_pj_face(world, character, zox_getv(pal, Position3D));
            zox_tst_pj_place(world, character, -6, 0.5f);
            const float away = float3_distance(zox_getv(pal, Position3D), zox_getv(character, Position3D));
            if (t > 10) {
                zox_tst_check(0, "it's [%.1f] from its owner, behaviour [%i]", away, zox_getv(pal, Behaviour));
                return 1;
            }
            if (t < 2 || away > zox_tst_pj_lag) {
                return 0;
            }
            zox_tst_pj_shoot(1, "pals_2_follow.bmp");
            // its owner can't hurt it, nor it them
            zox_tst_check(!damage_character(world, character, pal, 0, 5, float3_up) && !damage_character(world, pal, character, 0, 5, float3_up), "a pal and its owner hurt each other");
            zox_tst_pj_foe = zox_tst_pj_slime(world, zox_get_link(world, character, RealmLink), 21, 0, 0.5f);
            zox_tst_pj_next();
            return 0;
        }
        case 6: {
            zox_tst_waiting = "it to fight a foe of its owner's";
            zox_tst_pj_place(world, character, -6, 0.5f);
            const entity foe = zox_tst_pj_foe;
            if (zox_tst_pj_frames == 3) {
                zox_remove(foe, Coward);
            }
            zox_tst_pj_face(world, character, zox_getv(pal, Position3D));
            zox_setv(pal_health(world, pal), StatValue, zox_tst_pj_was.most);
            if (zox_valid(foe) && zox_has(foe, CombatState)) {     // what a fight that ends early did
                static uint said = 0;
                const uint state = zox_getv(pal, CombatState) | zox_getv(foe, CombatState) << 4 | zox_getv(pal, Behaviour) << 8 | zox_getv(foe, Behaviour) << 12 |
                    (uint) zox_is_linked_any(world, pal, AttackerLink) << 16 | (uint) zox_is_linked_any(world, foe, AttackerLink) << 17;
                if (state != said) {
                    said = state;
                    zox_log("[tst] fight at [%.2f]: combat [%i] [%i], behaviour [%i] [%i], attackers [%s] [%s], the foe's health [%.1f] of [%.1f], apart [%.1f]", t, zox_getv(pal, CombatState), zox_getv(foe, CombatState),
                        zox_getv(pal, Behaviour), zox_getv(foe, Behaviour), zox_getn(zox_get_link(world, pal, AttackerLink)), zox_getn(zox_get_link(world, foe, AttackerLink)),
                        zox_getv(pal_health(world, foe), StatValue), zox_getv(pal_health(world, foe), StatValueMax), float3_distance(zox_getv(pal, Position3D), zox_getv(foe, Position3D)));
                }
            }
            if (zox_valid(foe) && !zox_has(foe, Dead)) {
                if (t > 1.5 && zox_getv(foe, CombatState) == zox_combat_peace && !zox_tst_pj_fought) {
                    combat_on_hit(world, foe, character);
                }
                const entity against = zox_get_link(world, pal, AttackerLink);
                zox_tst_pj_fought |= against == foe ? 1 : 0;
                zox_tst_pj_fought |= zox_get_link(world, foe, AttackerLink) == pal ? 2 : 0;
                zox_tst_check(against != character, "it's fighting its owner");
                const float left = zox_getv(pal_health(world, foe), StatValue);
                if (zox_tst_pj_fought == 3) {
                    zox_tst_pj_shoot(2, "pals_3_fight.bmp");
                    if (left > 0.05f) {     // a hit's its last: whole still, a hurt one runs, and a pal leaves those be
                        zox_setv(pal_health(world, foe), StatValue, 0.05f);
                        zox_setv(pal_health(world, foe), StatValueMax, 0.05f);
                    }
                }
                return 0;
            }
            zox_tst_check(zox_tst_pj_fought == 3, "it never fought the foe [%i]", zox_tst_pj_fought);
            zox_tst_pj_next();
            return 0;
        }
        case 7:
            zox_tst_waiting = "it back by its owner, its fight over";
            zox_tst_pj_place(world, character, -6, 0.5f);
            if (zox_getv(pal, Behaviour) != zox_behaviour_follow || t < 1 || zox_is_linked_any(world, pal, AttackerLink)) {
                return 0;
            }
            zox_tst_pj_was = zox_tst_pj_look(world, pal);     // a level it won's its own
            pal_dismiss(world, pal);
            zox_tst_pj_next();
            return 0;
        case 8:
            zox_tst_waiting = "it put away";
            if (!zox_is_disabled(pal) || t < 1) {
                return 0;
            }
            zox_tst_pj_same(world, pal, "dismissed");
            zox_tst_check(!pals_out(world, player) && !zox_has(pal, PalRecalled), "it's out still");
            if (!zox_tst_pj_person) {
                const entity realm = zox_get_link(world, character, RealmLink);
                entity person = 0;
                zox_each_link(world, realm, CharacterLinks, kind) {
                    if (!person && zox_has(kind, Villager)) {
                        person = kind;
                    }
                }
                zox_tst_check(person, "the realm has no villager");
                const float scale = zox_getv(local_terrain, BlockScale);
                const int3 f = zox_tst_pj_feet;
                zox_tst_pj_person = spawn_character3_npc(world, person, realm, local_terrain, 77, 0, 0,
                    (float3) { (f.x + 3) * scale, (f.y + 1.2f) * scale, (f.z + 3) * scale }, quaternion_identity, NULL);
                zox_tst_pj_time = zox_current_time;
                return 0;
            }
            if (t < 3) {
                return 0;
            }
            zox_tst_check(pal_own(world, player, zox_tst_pj_person), "the villager can't be owned");
            pal_hold(world, zox_tst_pj_person);
            zox_remove(zox_tst_pj_person, PalCaptive);
            pal_put_away(world, zox_tst_pj_person);
            zox_tst_pj_next();
            return 0;
        case 9:
            if (zox_tst_pj_frames == 20) {
                zox_tst_check(zox_has(zox_tst_pj_person, SaveJournal), "the villager has no journal");
                zox_tst_pj_person_was = zox_tst_pj_look(world, zox_tst_pj_person);
            }
            if (zox_tst_pj_frames == 21) {      // in the action bar, it's in the same slot next time
                zox_set_link(world, pal_bar_slot(world, character, 4), DataLink, pal);
            }
            if (zox_tst_pj_frames < 90) {
                return 0;
            }
            // its slot's in its journal already, not only once the game's left (a window closed lost it)
            zox_tst_check(zox_has(pal, PalSlot) && zox_getv(pal, PalSlot) == 5 && !zox_has(pal, SaveDirty), "in the bar, its slot isn't saved");
            // fall through
        case 13:
            if (zox_screenshot_request[0]) {
                return 0;
            }
            zox_tst_load_time = zox_getv(local_realm, ClockTime);     // the continue checks the realm's clock
            zox_setv(local_game, GameStateTarget, zox_game_state_the_end);
            zox_tst_pj_next();
            return 0;
        case 10:
        case 14:
            zox_tst_waiting = "the main menu, the pal saved and gone";
            if (zox_getv(player, PlayerState) != zox_player_state_main_menu || zox_alive(pal)) {
                return 0;
            }
            zox_tst_pj_pal = 0;
            zox_tst_load_stage = 0;
            zox_tst_continue_loaded = 0;
            zox_tst_continue_confirmed = 0;
            zox_tst_pj_next();
            return 0;
        case 11:
            if (!zox_tst_continue_game_ready(world) || !zox_valid(character) || zox_is_disabled(character)) {
                return 0;
            }
            zox_tst_pj_pal = zox_tst_pj_mine(world, player, 2, 0, "continued,");
            if (!zox_tst_pj_pal) {
                return 1;
            }
            zox_tst_check(pal_slot_of(world, character, zox_tst_pj_pal) == 5, "continued, it's in slot [%i] of the bar, not [5]", pal_slot_of(world, character, zox_tst_pj_pal));
            zox_tst_check(zox_is_disabled(zox_tst_pj_pal), "stored, it's out");
            zox_tst_pj_same(world, zox_tst_pj_pal, "continued");
            zox_tst_pj_person_same(world, player, "continued, the villager:");
            zox_tst_pj_person = zox_tst_pj_mine(world, player, 2, 1, "continued,");
            zox_tst_check(!pal_body_mesh(world, zox_tst_pj_person), "the villager has a body before it's been out");
            pal_dress(world, zox_tst_pj_person);     // as the window does, looking at it
            const char* why = pal_summon(world, player, zox_tst_pj_pal);
            zox_tst_check(!why, "continued, it doesn't come out: %s", why);
            zox_tst_pj_next();
            return 0;
        case 12:
            zox_tst_waiting = "it out again";
            zox_tst_pj_face(world, character, zox_getv(pal, Position3D));
            if (!zox_tst_pj_landed(world, pal) || t < 3) {
                return 0;
            }
            if (!zox_tst_pj_person_out) {
                zox_tst_waiting = "the villager dressed, and stored again";
                if (!pal_body_mesh(world, zox_tst_pj_person) || !zox_is_disabled(zox_tst_pj_person)) {
                    return 0;
                }
                const char* why = pal_summon(world, player, zox_tst_pj_person);
                zox_tst_check(!why, "the villager doesn't come out: %s", why);
                zox_tst_pj_person_out = 1;
                return 0;
            }
            zox_tst_waiting = "the villager out";
            if (!zox_tst_pj_landed(world, zox_tst_pj_person)) {
                return 0;
            }
            if (zox_tst_pj_person_out == 1) {
                zox_tst_pj_same_as(world, zox_tst_pj_person, zox_tst_pj_person_was, "the villager, out");
                zox_tst_check(!zox_has(zox_tst_pj_person, Invisible), "the villager's unseen");
                zox_tst_check(pal_body_mesh(world, zox_tst_pj_person) && !zox_has(pal_body_mesh(world, zox_tst_pj_person), Invisible), "the villager out, its body isn't drawn");
                pal_dismiss(world, zox_tst_pj_person);
                zox_tst_pj_person_out = 2;
            }
            zox_tst_pj_same(world, pal, "out again");
            zox_tst_pj_shoot(3, "pals_4_again.bmp");
            zox_tst_pj_next();
            return 0;
        case 15:
            if (!zox_tst_continue_game_ready(world) || !zox_valid(character) || zox_is_disabled(character)) {
                return 0;
            }
            zox_tst_pj_pal = zox_tst_pj_mine(world, player, 2, 0, "left with it out,");
            if (!zox_tst_pj_pal) {
                return 1;
            }
            zox_tst_check(pal_slot_of(world, character, zox_tst_pj_pal) == 5, "left with it out, it's in slot [%i] of the bar, not [5]", pal_slot_of(world, character, zox_tst_pj_pal));
            zox_tst_pj_next();
            return 0;
        case 16:
            zox_tst_waiting = "it out by itself";
            if (!zox_tst_pj_landed(world, pal)) {
                return 0;
            }
            zox_tst_pj_same(world, pal, "out by itself");
            zox_tst_pj_person_same(world, player, "continued twice, the villager:");
            zox_tst_pj_person = zox_tst_pj_mine(world, player, 2, 1, "continued twice,");
            pal_dress(world, zox_tst_pj_person);
            zox_tst_pj_next();
            return 0;
        case 17: {
            zox_tst_waiting = "the villager called out as it's dressed";
            if (zox_tst_pj_frames == 2) {
                zox_tst_check(zox_has(zox_tst_pj_person, PalDressing), "the villager isn't being dressed");
                const char* why = pal_summon(world, player, zox_tst_pj_person);
                zox_tst_check(!why, "dressing, the villager doesn't come out: %s", why);
            }
            if (t < 2 || !zox_tst_pj_landed(world, zox_tst_pj_person)) {
                return 0;
            }
            zox_tst_check(!zox_has(zox_tst_pj_person, PalDressing) && !zox_has(zox_tst_pj_person, Invisible), "the villager's dressing still");
            zox_tst_check(pal_body_mesh(world, zox_tst_pj_person) && !zox_has(pal_body_mesh(world, zox_tst_pj_person), Invisible), "called out as it's dressed, its body isn't drawn");
            zox_tst_pj_same_as(world, zox_tst_pj_person, zox_tst_pj_person_was, "called out dressing, the villager");
            zox_tst_pj_next();
            return 0;
        }
    }
    return 1;
}

void zox_tst_pals_journey_check(ecs* world) {
    zox_tst_check(zox_tst_pj_stage == 18, "it stopped at stage [%i]", zox_tst_pj_stage);
}
