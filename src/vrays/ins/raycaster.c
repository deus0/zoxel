// a character's raycaster: casts from its own place the way it faces, a child of what it's on (its character, a
//  player's head bone: controllers3/sys/raycaster.c)
entity spawn_raycaster(ecs* world, entity character) {
    const entity e = zox_ins(world, prefab_raycaster);
    zox_name("raycaster");
    zox_setv(e, Position3D, zox_getv(character, Position3D));
    zox_setv(e, Rotation3D, zox_getv(character, Rotation3D));
    zox_set_link(world, e, CharacterLink, character);
    zox_set_link(world, character, RaycasterLink, e);
    zox_set_parent(world, e, character);
    return e;
}
