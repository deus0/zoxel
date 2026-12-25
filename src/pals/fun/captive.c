// A character held by a ball, put away in it, and out again: the same entity all along, everything it is stays on it

// a body and everything of it (its bones, stats, skills, meshes, labels) on or off: off, no system sees any of it
static void pal_tree_enable(ecs* world, entity e, byte enabled) {
    if (!zox_valid(e)) {
        return;
    }
    zox_each_link(world, e, ElementLinks, element) {
        pal_tree_enable(world, element, enabled);
    }
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            pal_tree_enable(world, it.entities[i], enabled);
        }
    }
    zox_set_enabled_id(e, enabled);
}

// out of any fight: its own, and anyone's with it
void pal_leave_combat(ecs* world, entity e) {
    entity_array_d* foes = zox_linked_collect(world, AttackerLink, e);
    for (size_t i = 0; i < foes->size; i++) {
        zox_set_link(world, foes->data[i], AttackerLink, 0);
    }
    dispose_entity_array_d(foes);
    zox_set_link(world, e, AttackerLink, 0);
    if (zox_has(e, CombatState)) {
        zox_setv(e, CombatState, zox_combat_peace);
    }
    if (zox_has(e, Behaviour)) {
        unfollow(world, e);
        zox_setv(e, Behaviour, zox_has(e, DefaultBehaviour) ? zox_getv(e, DefaultBehaviour) : 0);
    }
}

// a ball has it: still, let through, where it stood kept, and its home's too
void pal_hold(ecs* world, entity e) {
    zox_add(e, PalCaptive);
    if (!zox_has(e, NpcKept)) {
        npc_keep(world, e);
    }
    zox_setv(e, PalSpot, zox_getv(e, Position3D));
    movement_lock(world, e, movement_lock_held);
    zox_add(e, NoClip);
    zox_setv(e, Velocity3D, float3_zero);
    if (zox_has(e, AnimationState)) {
        zox_setv(e, AnimationState, zox_animation_none);    // its idle breathing sets the scale we shrink
    }
    if (zox_has(e, SkillUsing)) {
        skill_using_end(world, e);      // a lash of its tentacle, a pounce (its squash)
        if (zox_has(e, Scale3)) {
            zox_remove(e, Scale3);
        }
    }
}

// into the ball: out of its fight (till now it still wants it), its chunk, what burnt it out, and off
void pal_put_away(ecs* world, entity e) {
    pal_leave_combat(world, e);
    const entity chunk = zox_get_link(world, e, ChunkLink);
    if (zox_valid(chunk) && zox_has(chunk, ChunkEntities)) {
        remove_from_ChunkEntities(zox_getm(chunk, ChunkEntities), e);
    }
    zox_set_link(world, e, ChunkLink, 0);
    const entity bar = zox_get_link(world, e, HealthbarLink);
    if (zox_valid(bar)) {
        zox_delete(bar);
    }
    entity_array_d* burns = zox_children_collect(world, e, zox_id(Dot));
    for (size_t i = 0; i < burns->size; i++) {
        const entity emitter = zox_get_link(world, burns->data[i], ParticlesEmitter);
        if (zox_valid(emitter)) {
            zox_delete(emitter);
        }
        zox_delete(burns->data[i]);
    }
    dispose_entity_array_d(burns);
    zox_setv(e, PalStoredAt, zox_current_time);
    zox_add(e, PalStored);
    zox_add(e, PalIconWanted);
    pal_tree_enable(world, e, 0);
}

// out of a ball at a place, on its way to a spot (sys/release.c lands it there)
void pal_bring_out(ecs* world, entity e, float3 from, float3 spot) {
    pal_tree_enable(world, e, 1);
    movement_lock(world, e, movement_lock_held);
    zox_add(e, NoClip);
    zox_setv(e, Position3D, from);
    zox_setv(e, Scale1, 0.05f);
    zox_setv(e, PalFrom, from);
    zox_setv(e, PalSpot, spot);
    zox_setv(e, PalReleased, 0);
}

// landed: its own again
void pal_let_go(ecs* world, entity e) {
    zox_remove(e, PalCaptive);
    zox_remove(e, PalReleased);
    zox_remove(e, NoClip);
    zox_setv(e, Scale1, 1);
    zox_setv(e, Velocity3D, float3_zero);
    movement_unlock(world, e, movement_lock_held);
    if (zox_is_linked_any(world, e, PalOwner)) {
        // its owner's: it follows them
        zox_setv(e, DefaultBehaviour, zox_behaviour_follow);
        zox_setv(e, Behaviour, zox_behaviour_follow);
        zox_setv(e, PalStuck, 0);
    } else {
        npc_let_go(world, e);
    }
}
