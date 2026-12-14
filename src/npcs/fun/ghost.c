// a ghost's kind (doc/design/ghosts.md): a humanoid kind (prefab) made a ghost, one body for every ghost (XR's while
//  its body's down: xr/fun/body.c; a ghost monster: its kind Monster too, its own data)
//  - no legs (Ghost: parts/sys/character.c), see through (its MaterialLink, a TransparentMaterial at alpha: drawn by
//    rendering3's skeleton3_transparent_render_system), floating over the ground (sys/ghost.c, no gravity)
//  - particles streaming off its hips, down and away (a streamer, its child), in streams (the realm's colour)
#define ghost_streams_rate 30           // a second
#define ghost_streams_life 0.9f         // seconds
#define ghost_streams_fall 0.6f         // metres a second squared, downward
#define ghost_streams_below 0.15f       // metres under its middle

entity spawn_character3_meta_ghost(ecs* world, entity prefab, entity realm, lint seed, const char* name, float alpha,
    color streams)
{
    const entity e = spawn_character3_meta(world, prefab, realm, seed, name, 0);
    zox_add(e, Ghost);
    zox_add(e, DisableGravity);
    const entity material = spawn_vox_material_see_through(world, alpha);
    zox_set_parent(world, material, realm);
    zox_link(world, e, MaterialLink, material);
    const entity trail = add_prefab_particle3_streamer(world, e, ghost_streams_rate, ghost_streams_life,
        (float3) { 0.12f, 0.04f, 0.08f }, -ghost_streams_fall);
    zox_setv(trail, Color, streams);
    zox_setv(trail, LocalPosition3D, ((float3) { 0, -ghost_streams_below, 0 }));
    return e;
}

// the realm's ghost kind (Ghost, not a Monster: XR's), 0 if it has none
static inline entity realm_ghost_kind(ecs* world, entity realm) {
    entity found = 0;
    zox_each_link(world, realm, CharacterLinks, meta) {
        if (zox_has(meta, Ghost) && !zox_has(meta, Monster)) {
            found = meta;
        }
    }
    return found;
}
