// Spawns instrument entities (pre/instrument.c), each with its base sound to generate

// its base sound, generated next (instrument_generate_system, or by its graph: instrument_graph_system)
entity spawn_instrument_sound(ecs* world, entity instrument, byte type, byte take) {
    const uint length = instrument_base_length(type);
    SoundData data = { length, soundpool_alloc(length) };
    if (!data.value) {
        zox_loge("Failed to [soundpool_alloc] inside [spawn_instrument_sound]");
        return 0;
    }
    zox_instance(prefab_instrument_sound);
    zox_set(e, InstrumentType, { type });
    zox_set(e, SoundFrequency, { instrument_take_frequency(type, take) });
    zox_set_ptr(e, SoundData, data);
    if (instruments[type].graph) {
        const entity graph = *instruments[type].graph;
        graph_stack(world, graph);  // compiled here, on the main thread: its runs on workers only read it
        zox_set_link(world, e, NodeGraphLink, graph);
        zox_add(e, GenerateInstrumentGraph);
    } else {
        zox_add(e, GenerateInstrument);
    }
    zox_set_parent(world, e, instrument);
    return e;
}

entity spawn_instrument(ecs* world, entity holder, byte type, byte take) {
    zox_instance(prefab_instrument);
    zox_set_unique_name(e, instruments[type].name);
    zox_set(e, InstrumentType, { type });
    zox_set_parent(world, e, holder);
    spawn_instrument_sound(world, e, type, take);
    return e;
}

// a holder of every instrument with a base sound, one a take, under parent (a realm)
entity spawn_instruments(ecs* world, entity parent) {
    zox_instance(prefab_instruments);
    if (parent) {
        zox_set_parent(world, e, parent);
    }
    for (byte type = instrument_none + 1; type < instrument_end; type++) {
        for (byte take = 0; instrument_has_base(type) && take < instrument_takes(type); take++) {
            spawn_instrument(world, e, type, take);
        }
    }
    return e;
}
