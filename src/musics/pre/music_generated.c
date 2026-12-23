entity spawn_prefab_music_generated(ecs *world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("music_generated");
    zox_add(e, Generate);
    zox_set(e, MusicNote, { 0 });
    zox_set(e, InstrumentType, { instrument_piano });
    zox_set(e, MusicStyle, { 0 });
    zox_set(e, MusicCalm, { 0 });
    zox_set(e, Seed, { 0 });
    return e;
}

entity spawn_music_generated(ecs *world, entity prefab, lint seed, byte instrument, byte style) {
    zox_instance(prefab);
    zox_name("music");
    // NOTE: Notes are children, kept in play order
    zox_add_ordered_children(e);
    zox_set(e, Seed, { seed });
    zox_set(e, InstrumentType, { instrument });
    zox_set(e, MusicStyle, { style });
    return e;
}