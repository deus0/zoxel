// tst: pal_rules, who's whose, how many come out, and that they stay who they are; on zoxball_catch's floor, no game
//  - a pal's owned once, by one; its order in the collection's when it was caught
//  - put away all of it's off (its stats too), out again it's all on, the same entity, name and health
//  - no more out than its owner's limit; not someone else's, not one that's out
//  - owner and pals can't hurt each other, a foe they can
//  - its health gone it faints, not dies: in its ball, resting, out again after with half its health
//  - a foe on its owner's its own to fight, and gone it goes back to following
//  - all called in, and out again
//  - in its owner's box each has a slot of its own, stays in the one it's put in, and is back there in a box made again
//  - each stage waits on what they are, never on time; on a clock of its own (zox_tst_step), the same frames every run
//  - run: bash bsh/tst.sh pal_rules
entity zox_tst_pr_owner = 0, zox_tst_pr_other = 0, zox_tst_pr_foe = 0, zox_tst_pr_pals[3];
int zox_tst_pr_stage = 0, zox_tst_pr_frames = 0;
double zox_tst_pr_time = 0;

static void zox_tst_pr_next(void) {
    zox_tst_pr_stage++;
    zox_tst_pr_frames = 0;
    zox_tst_pr_time = zox_current_time;
}

static byte zox_tst_pr_out(ecs* world, entity e) {
    return !zox_is_disabled(e) && zox_has(e, PalSummoned) && !zox_has(e, PalReleased) && !zox_has(e, PalCaptive);
}

static byte zox_tst_pr_away(ecs* world, entity e) {
    return zox_is_disabled(e) && !zox_has(e, PalSummoned) && !zox_has(e, PalRecalled) && !zox_has(e, PalCaptive);
}

static byte zox_tst_pr_refused(ecs* world, entity owner, entity pal, const char* why) {
    const char* said = pal_summon(world, owner, pal);
    const byte same = said && !strcmp(said, why);
    zox_tst_check(same, "summoned, it's [%s], not [%s]", said ? said : "out", why);
    return same;
}

// what's in each slot of the box, the three by their number from 1, 0 for none
static void zox_tst_pr_box(ecs* world, int first, int second, int third, const char* when) {
    const int expected[] = { first, second, third };
    const entity box = pal_box(world, zox_tst_pr_owner);
    for (int i = 0; i < 3; i++) {
        const entity slot = zox_valid(box) ? zox_get_slot_by_data(world, box, zox_tst_pr_pals[i]) : 0;
        const int at = slot ? (int) zox_getv(slot, ChildIndex) + 1 : 0;
        zox_tst_check(at == expected[i], "%s, [%i]'s in slot [%i], not [%i]", when, i, at, expected[i]);
    }
}

byte zox_tst_pal_rules_ready(ecs* world) {
    entity* pals = zox_tst_pr_pals;
    const entity owner = zox_tst_pr_owner, foe = zox_tst_pr_foe;
    const double t = zox_current_time - zox_tst_pr_time;
    zox_tst_progress(zox_tst_pr_stage * 10000 + ++zox_tst_pr_frames);
    if (zox_tst_pr_stage && t > 10) {
        zox_tst_check(0, "stuck at stage [%i], waiting for [%s]", zox_tst_pr_stage, zox_tst_waiting);
        return 1;
    }
    switch (zox_tst_pr_stage) {
        case 0: {
            zox_tst_step(1.0 / 60);
            const int3 chunks[] = { { 0, 0, 0 } };
            zox_tst_zc_terrain = zox_tst_tc_spawn_terrain(world, chunks, 1, zox_tst_zc_solid);
            zox_tst_pr_owner = zox_tst_zc_character(world, (float3) { 3, 2.5f, 3 });
            zox_tst_pr_other = zox_tst_zc_character(world, (float3) { 6.5f, 2.5f, 6.5f });
            zox_tst_pr_foe = zox_tst_zc_character(world, (float3) { 6, 2.5f, 3 });
            for (int i = 0; i < 3; i++) {
                pals[i] = zox_tst_zc_character(world, (float3) { 1.5f + i, 2.5f, 5 });
                zox_setv(pals[i], Behaviour, zox_behaviour_idle);
                zox_setv(pals[i], TargetPosition, float3_zero);     // as an npc has, to follow with
                zox_setv(pals[i], MoveSpeed, 0);
                zox_setv(pals[i], MoveToBuffer, 0);
            }
            zox_setv(zox_tst_pr_owner, PalLimit, 1);
            zox_tst_pr_next();
            return 0;
        }
        case 1:
            for (int i = 0; i < 3; i++) {
                zox_tst_check(pal_own(world, owner, pals[i]), "[%i] can't be owned", i);
                zox_tst_check(!pal_own(world, owner, pals[i]) && !pal_own(world, zox_tst_pr_other, pals[i]), "[%i]'s owned twice", i);
                pal_hold(world, pals[i]);
                zox_remove(pals[i], PalCaptive);
                pal_put_away(world, pals[i]);
            }
            zox_tst_pr_next();
            return 0;
        case 2: {
            zox_tst_waiting = "them put away";
            for (int i = 0; i < 3; i++) {
                if (!zox_tst_pr_away(world, pals[i])) {
                    return 0;
                }
            }
            entity_array_d* mine = pals_collect(world, owner);
            zox_tst_check(mine->size == 3, "[%i] in the collection, not 3", (int) mine->size);
            for (size_t i = 0; i < mine->size && i < 3; i++) {
                zox_tst_check(mine->data[i] == pals[i] && zox_getv(pals[i], PalOrder) == i + 1, "[%i] isn't in its place", (int) i);
                zox_tst_check(zox_tst_pr_away(world, pals[i]) && zox_is_disabled(pal_health(world, pals[i])), "[%i] isn't all away", (int) i);
            }
            dispose_entity_array_d(mine);
            // the box: the second put in the third's place, swapped, the first in an empty one
            pal_box_fill(world, owner);
            zox_tst_pr_box(world, 1, 2, 3, "caught");
            entity box = pal_box(world, owner);
            zox_tst_check(data_ui_transfer(world, pal_box_slot(world, box, 1), pal_box_slot(world, box, 2)), "two can't be swapped");
            zox_tst_check(data_ui_transfer(world, pal_box_slot(world, box, 0), pal_box_slot(world, box, 9)), "one can't be put in an empty slot");
            zox_tst_check(!can_place_in_slot(world, pal_box_slot(world, box, 0), foe), "what's no pal goes in the box");
            pal_box_fill(world, owner);
            zox_tst_pr_box(world, 10, 3, 2, "moved");
            zox_delete(box);
            pal_box_fill(world, owner);
            zox_tst_pr_box(world, 10, 3, 2, "its box made again");
            zox_tst_check(!pals_out(world, zox_tst_pr_other), "another has pals out");
            zox_tst_pr_refused(world, zox_tst_pr_other, pals[0], "That's not your pal");
            zox_tst_check(!pal_summon(world, owner, pals[0]), "the first can't come out");
            zox_tst_pr_refused(world, owner, pals[0], "Already out");
            zox_tst_pr_refused(world, owner, pals[1], "Too many are out");
            zox_setv(owner, PalLimit, 2);
            zox_tst_check(!pal_summon(world, owner, pals[1]), "the second can't come out, the limit's 2");
            zox_tst_pr_refused(world, owner, pals[2], "Too many are out");
            zox_tst_pr_next();
            return 0;
        }
        case 3:
            zox_tst_waiting = "two of them out";
            if (!zox_tst_pr_out(world, pals[0]) || !zox_tst_pr_out(world, pals[1])) {
                return 0;
            }
            for (int i = 0; i < 2; i++) {
                zox_tst_check(!zox_is_disabled(pal_health(world, pals[i])) && zox_tst_combat_health(world, pals[i]) == 10, "[%i]'s health is [%.1f], not 10", i, zox_tst_combat_health(world, pals[i]));
                zox_tst_check(!strcmp(zox_getv(pals[i], ZoxName), "bob") && zox_getv(pals[i], Scale1) == 1, "[%i] isn't itself", i);
                zox_tst_check(!zox_has(pals[i], NoClip) && !zox_has(pals[i], DisableMovement), "[%i]'s held still", i);
                zox_tst_check(!damage_character(world, owner, pals[i], 0, 5, float3_up) && !damage_character(world, pals[i], owner, 0, 5, float3_up), "[%i] and its owner hurt each other", i);
            }
            zox_tst_check(float3_distance(zox_getv(pals[0], Position3D), zox_getv(pals[1], Position3D)) > 0.4f, "they stand in each other");
            zox_tst_check(!damage_character(world, pals[0], pals[1], 0, 5, float3_up), "pals hurt each other");
            zox_tst_check(zox_is_disabled(pals[2]), "the third's out too");
            combat_on_hit(world, pals[0], pals[1]);
            zox_tst_check(zox_get_link(world, pals[0], AttackerLink) != pals[1], "pals fight each other");
            combat_on_hit(world, foe, owner);
            zox_tst_pr_next();
            return 0;
        case 4:
            zox_tst_waiting = "both to fight who's on their owner";
            if (zox_get_link(world, pals[0], AttackerLink) != foe || zox_get_link(world, pals[1], AttackerLink) != foe) {
                return 0;
            }
            zox_tst_check(damage_character(world, pals[0], foe, 0, 2, float3_up) > 0, "a pal can't hurt a foe");
            zox_delete(foe);
            zox_tst_pr_next();
            return 0;
        case 5:
            zox_tst_waiting = "them to leave a fight whose foe's gone";
            if (zox_is_linked_any(world, pals[0], AttackerLink) || zox_getv(pals[0], CombatState) != zox_combat_peace ||
                zox_getv(pals[0], Behaviour) != zox_behaviour_follow)
            {
                return 0;
            }
            damage_character(world, zox_tst_pr_other, pals[0], 0, 1000, float3_up);
            zox_tst_pr_next();
            return 0;
        case 6:
            zox_tst_waiting = "it to faint and go in";
            zox_tst_check(zox_valid(pals[0]), "it died");
            if (!zox_valid(pals[0])) {
                return 1;
            }
            zox_tst_check(!zox_has(pals[0], Dead), "it's dead, not fainted");
            if (!zox_tst_pr_away(world, pals[0])) {
                return 0;
            }
            zox_tst_check(pals_out(world, owner) == 1, "[%i] are out, not 1", (int) pals_out(world, owner));
            zox_tst_pr_refused(world, owner, pals[0], "It's still resting");
            zox_setv(pals[0], PalRestUntil, 0);
            zox_tst_check(!pal_summon(world, owner, pals[0]), "rested, it can't come out");
            zox_tst_pr_next();
            return 0;
        case 7: {
            zox_tst_waiting = "it out again";
            if (!zox_tst_pr_out(world, pals[0])) {
                return 0;
            }
            const float health = zox_tst_combat_health(world, pals[0]);
            zox_tst_check(health >= 5 && health < 7, "fainted and rested its health's [%.1f], not half", health);
            zox_tst_check(pals_call(world, owner) == 2 && !pals_out(world, owner), "they aren't all called in");
            zox_tst_pr_next();
            return 0;
        }
        case 8:
            zox_tst_waiting = "all of them in";
            if (!zox_tst_pr_away(world, pals[0]) || !zox_tst_pr_away(world, pals[1])) {
                return 0;
            }
            zox_tst_check(pals_call(world, owner) == 2 && pals_out(world, owner) == 2, "called out it isn't as many as can be");
            zox_tst_pr_next();
            return 0;
        case 9:
            zox_tst_waiting = "them out by their owner, who dies";
            if (!zox_tst_pr_out(world, pals[0])) {
                return 0;
            }
            zox_add(owner, Dead);
            zox_tst_pr_next();
            return 0;
        case 10:
            zox_tst_waiting = "them in, their owner dead";
            if (!zox_tst_pr_away(world, pals[0]) || !zox_tst_pr_away(world, pals[1])) {
                return 0;
            }
            zox_tst_pr_refused(world, owner, pals[0], "Not now");
            zox_tst_pr_next();
            return 1;
    }
    return 1;
}

void zox_tst_pal_rules_check(ecs* world) {
    zox_tst_check(zox_tst_pr_stage == 11, "it stopped at stage [%i]", zox_tst_pr_stage);
    for (int i = 0; i < 3; i++) {
        zox_tst_check(zox_valid(zox_tst_pr_pals[i]), "[%i]'s gone", i);
    }
}
