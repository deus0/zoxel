// A pal back from its journal has no body till it's first out: none's made for one that's off. Looked at in the window
//  before that, it's dressed: on for the few frames its body takes, held still under the world, then off again
//  - never Invisible: its body's mesh made then takes that from it and keeps it, it came out with no model
#define pal_dress_most 6.0f         // seconds, then it's put away as it is
#define pal_dress_under 60.0f

// the mesh its body's drawn with, 0 while there's none: its skeleton's, or (a slime) the one its renderer shares
entity pal_body_mesh(ecs* world, entity pal) {
    const entity skeleton = get_skeleton(world, pal);
    entity mesh = zox_valid(skeleton) ? zox_get_link(world, skeleton, ActiveMesh) : 0;
    if (!zox_valid(mesh)) {
        const entity renderer = zox_get_link(world, pal, RendererLink);
        mesh = zox_valid(renderer) ? zox_get_link(world, renderer, InstanceLink) : 0;
    }
    return zox_valid(mesh) && mesh_index_count(world, mesh) ? mesh : 0;
}

void pal_dress(ecs* world, entity pal) {
    if (!zox_is_disabled(pal) || zox_has(pal, PalDressing) || zox_has(pal, PalUndressable) || pal_body_mesh(world, pal)) {
        return;
    }
    const entity character = pal_owner_character(world, zox_get_link(world, pal, PalOwner));
    if (!character) {
        return;
    }
    pal_tree_enable(world, pal, 1);
    movement_lock(world, pal, movement_lock_held);
    zox_add(pal, NoClip);
    zox_setv(pal, Position3D, float3_add(zox_getv(character, Position3D), (float3) { 0, -pal_dress_under, 0 }));
    zox_setv(pal, PalDressing, 0);
}

// one dressed is put away again: from the journals' system (journal.c), where a call or a click this frame's already seen,
//  so one called out meanwhile stays out
static void pals_dress_end(ecs* world) {
    entity_array_d* pals = zox_each_collect(world, zox_id(PalDressing));
    for (size_t i = 0; i < pals->size; i++) {
        const entity e = pals->data[i];
        const float time = zox_getv(e, PalDressing) + (float) zox_delta_time;
        const byte out = zox_has(e, PalSummoned), dressed = pal_body_mesh(world, e) != 0;
        if (!out && !dressed && time < pal_dress_most) {
            zox_setv(e, PalDressing, time);
            continue;
        }
        zox_remove(e, PalDressing);
        if (out) {
            continue;       // it's on its way
        }
        if (!dressed) {
            zox_add(e, PalUndressable);     // not tried again and again
        }
        const byte rested = zox_has(e, PalStoredAt);
        const double since = rested ? zox_getv(e, PalStoredAt) : 0;
        pal_put_away(world, e);
        if (rested) {
            zox_setv(e, PalStoredAt, since);
        }
    }
    dispose_entity_array_d(pals);
}
