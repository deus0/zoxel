// whose a pal is: its owner's (PalOwner) a player, whichever character is theirs now, or a character without one
entity pal_owner_of(ecs* world, entity character) {
    const entity player = zox_valid(character) ? zox_get_link(world, character, PlayerLink) : 0;
    return zox_valid(player) ? player : character;
}

// the character an owner is in the world as, 0 without one (between a death and a respawn)
entity pal_owner_character(ecs* world, entity owner) {
    if (!zox_valid(owner)) {
        return 0;
    }
    const entity character = zox_has(owner, Character3) ? owner : zox_get_link(world, owner, CharacterLink);
    return zox_valid(character) && !zox_is_disabled(character) ? character : 0;
}

// how many of its pals are out, or on their way
uint pals_out(ecs* world, entity owner) {
    uint count = 0;
    zox_each_linked(world, PalOwner, owner, pal) {
        count += zox_has(pal, PalSummoned);
    }
    return count;
}

// how many it can have out: its own (PalLimit), else the setting's
byte pal_limit_of(ecs* world, entity owner) {
    return zox_has(owner, PalLimit) ? zox_getv(owner, PalLimit) : pal_limit;
}

// its collection, in the order they were caught (the caller disposes it)
entity_array_d* pals_collect(ecs* world, entity owner) {
    entity_array_d* pals = zox_linked_collect(world, PalOwner, owner);
    for (size_t i = 1; i < pals->size; i++) {
        const entity pal = pals->data[i];
        const uint order = zox_getv(pal, PalOrder);
        size_t j = i;
        for (; j && zox_getv(pals->data[j - 1], PalOrder) > order; j--) {
            pals->data[j] = pals->data[j - 1];
        }
        pals->data[j] = pal;
    }
    return pals;
}

// a kind of ball's own number, the same each session: its name's, as it has no ID to save a link by
uint pal_ball_key(ecs* world, entity kind) {
    const char* name = zox_valid(kind) ? zox_get_name(kind) : NULL;
    return name ? (uint) seed_of(0, name, 0) : 0;
}

// the realm's kind of ball a pal was caught with, its plainest if that's not known or not there
static entity pal_ball_kind(ecs* world, entity pal) {
    const entity realm = zox_get_link(world, pal, RealmLink);
    if (!zox_valid(realm)) {
        return 0;
    }
    const uint key = zox_has(pal, PalBall) ? zox_getv(pal, PalBall) : 0;
    entity plainest = 0, own = 0;
    entity_array_d* items = zox_children_collect(world, realm, zox_id(ItemZoxball));
    for (size_t i = 0; i < items->size; i++) {
        const entity kind = items->data[i];
        if (key && pal_ball_key(world, kind) == key) {
            own = kind;
        }
        if (!plainest || zox_getv(kind, ZoxballPower) < zox_getv(plainest, ZoxballPower)) {
            plainest = kind;
        }
    }
    dispose_entity_array_d(items);
    return own ? own : plainest;
}

// what a pal comes and goes in: its ball's colour
color pal_ball_color(ecs* world, entity pal) {
    const entity kind = zox_get_link(world, pal, ActionHeld);
    return zox_valid(kind) ? zox_getv(kind, Color) : zoxball_kind_color;
}

// a pal's used from its owner's action bar (sys/use.c), its kind of ball held for it (0: by its PalBall); its journal's
//  its own (SaveApart)
void pal_ready(ecs* world, entity pal, entity kind) {
    zox_add(pal, Faints);
    zox_add(pal, SaveApart);
    zox_add(pal, ActionOwnUse);
    kind = zox_valid(kind) ? kind : pal_ball_kind(world, pal);
    if (kind) {
        zox_set_link(world, pal, ActionHeld, kind);
    }
}

// a caught character becomes an owner's: the same entity, linked, and the kind of ball it's in (0 the plainest); 0 if
//  it's someone's already
byte pal_own_in(ecs* world, entity owner, entity pal, entity kind) {
    if (!zox_valid(owner) || !zox_valid(pal) || zox_is_linked_any(world, pal, PalOwner)) {
        return 0;
    }
    uint order = 0;
    zox_each_linked(world, PalOwner, owner, other) {
        order = zox_getv(other, PalOrder) > order ? zox_getv(other, PalOrder) : order;
    }
    zox_link(world, pal, PalOwner, owner);
    zox_setv(pal, PalOrder, order + 1);
    zox_setv(pal, PalBall, pal_ball_key(world, kind));
    pal_ready(world, pal, kind);
    zox_add(pal, PalJournalBind);       // saved from now on (sys/journal.c)
    return 1;
}

byte pal_own(ecs* world, entity owner, entity pal) {
    return pal_own_in(world, owner, pal, 0);
}

static inline entity pal_health(ecs* world, entity pal) {
    return zox_get_child_by_id(world, pal, zox_id(StatHealth));
}

// seconds a fainted pal still has to rest, 0 when it can come out
float pal_rest_left(ecs* world, entity pal) {
    const double left = zox_has(pal, PalRestUntil) ? zox_getv(pal, PalRestUntil) - zox_current_time : 0;
    return left > 0 ? (float) left : 0;
}
