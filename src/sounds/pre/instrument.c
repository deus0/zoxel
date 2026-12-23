// Instruments as entities: a holder (Instruments) with an Instrument child a type, each with its base sound, a Sound
//  child generated once (instrument_generate_system, or its graph: instrument_graph_system), never played itself; a generated sound links its instrument
//  (InstrumentLink) and is read from that base sound (mix/note.c)
//  - a realm's, spawned at its music step (musics), sound_instruments points to the playing realm's holder; without
//      one (the main menu) sounds generate by their instrument's functions
//  - one with takes (the smashes) is an Instrument child a take, each with its own base sound: a sound links the one it
//      picks as it spawns (pick_instrument), so what it reads and its peak are of the same take
//  - spawned by spawn_instruments (bop/instrument_entities.c)
entity sound_instruments;

entity spawn_prefab_instruments(ecs *world) {
    zox_prefab();
    zox_prefab_name("instruments");
    zox_add(e, Instruments);
    return e;
}

entity spawn_prefab_instrument(ecs *world) {
    zox_prefab();
    zox_prefab_name("instrument");
    zox_add(e, Instrument);
    zox_set(e, InstrumentType, { 0 });
    return e;
}

entity spawn_prefab_instrument_sound(ecs *world) {
    zox_prefab();
    zox_prefab_name("instrument_sound");
    zox_add(e, Sound);
    zox_set(e, InstrumentType, { 0 });
    zox_set(e, SoundFrequency, { 0 });     // what it's made at
    zox_set(e, SoundData, { 0 });
    zox_set(e, SoundPeaks, { 0 });
    return e;
}

// the holder's instrument of a type (its first take), 0 if it has none
entity find_instrument(ecs* world, entity holder, byte type) {
    if (!zox_valid(holder)) {
        return 0;
    }
    entity found = 0;
    iter it = zox_children(world, holder);
    while (!found && zox_children_next(it)) {
        for (int i = 0; i < it.count && !found; i++) {
            const entity e = it.entities[i];
            if (zox_has(e, Instrument) && zox_getv(e, InstrumentType) == type) {
                found = e;
            }
        }
    }
    if (found) {
        zox_children_end(it);
    }
    return found;
}

// the holder's instrument a sound plays: any of its takes, as likely each, 0 if it has none
entity pick_instrument(ecs* world, entity holder, byte type) {
    if (!zox_valid(holder)) {
        return 0;
    }
    entity picked = 0;
    int takes = 0;
    iter it = zox_children(world, holder);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_has(e, Instrument) && zox_getv(e, InstrumentType) == type && (!takes++ || zox_rand() % takes == 0)) {
                picked = e;
            }
        }
    }
    return picked;
}

// an instrument's base sound once generated, 0 before
entity instrument_base_entity(ecs* world, entity instrument) {
    if (!zox_valid(instrument)) {
        return 0;
    }
    const entity sound = zox_get_child_by_id(world, instrument, zox_id(Sound));
    if (!zox_valid(sound) || zox_has(sound, GenerateInstrument) || zox_has(sound, GenerateInstrumentGraph)) {
        return 0;
    }
    const SoundData* data = zox_get(sound, SoundData);
    return data && data->value ? sound : 0;
}

const SoundData* instrument_base_sound(ecs* world, entity instrument) {
    const entity sound = instrument_base_entity(world, instrument);
    return sound ? zox_get(sound, SoundData) : 0;
}
