// Saves: each pal its own journal (saves), the character itself in it, in its owner's folder (their collection):
//  <realm>/pals/<player>/<id>.journal
//  - its place in that folder is whose it is, so one bad file loses no other, and no list of them can disagree
//  - only a player's: a character's own pals (an npc's) go with it

// a player's pals' folder (freed by the caller), NULL for a realm without one (a joined room's)
char* pals_folder(ecs* world, entity player) {
    const entity realm = zox_get_link(world, zox_get_parent(world, player), RealmLink);
    if (!zox_has(player, Player) || !zox_valid(realm) || !zox_has(realm, FolderPath) || !zox_get(realm, FolderPath)->value[0]) {
        return NULL;
    }
    char file[32], name[64];
    get_player_journal_file(player, file, sizeof(file));
    const char* dot = strrchr(file, '.');
    snprintf(name, sizeof(name), "pals%s%.*s", character_slash, dot ? (int) (dot - file) : (int) strlen(file), file);
    return join_path(zox_get(realm, FolderPath)->value, name);
}

// a realm's kinds and their stats named the same each session, by their name and seed (from the realm's), so a pal's
//  journal finds its own; its stats are their kind's (SavePrefabSource), not made again beside them
void pal_kinds_saved(ecs* world, entity realm) {
    entity_array_d* kinds = create_entity_array_d(initial_dynamic_array_size);
    zox_each_link(world, realm, CharacterLinks, kind) {
        entity_array_d_add(kinds, kind);
    }
    for (size_t i = 0; i < kinds->size; i++) {
        const entity kind = kinds->data[i];
        if (zox_has(kind, PalKind)) {
            continue;
        }
        char key[56];
        snprintf(key, sizeof(key), "%.32s_%lli", zox_getv(kind, ZoxName), (long long) zox_getv(kind, Seed));
        zox_set_persistent_name(world, kind, key);
        entity_array_d* children = zox_children_collect(world, kind, zox_id(Stat));
        for (size_t j = 0; j < children->size; j++) {
            const entity stat = children->data[j], base = zox_getp(world, stat);
            if (!base || !zox_get_name(base)) {
                continue;
            }
            zox_set_persistent_name(world, stat, zox_get_name(base));
            zox_link(world, stat, SavePrefabSource, stat);
        }
        dispose_entity_array_d(children);
        zox_add(kind, PalKind);
    }
    dispose_entity_array_d(kinds);
}

// what of a character is its own to keep: its stats, skills, items; each an ID, its stats their kind's
static byte pal_identify(ecs* world, entity pal) {
    const entity kind = zox_getp(world, pal);
    if (!kind || !zox_has(kind, PalKind)) {
        return 0;
    }
    if (!zox_has(pal, ID) || !zox_getv(pal, ID)) {
        if (!assign_entity_id(world, pal)) {
            return 0;
        }
    }
    byte ok = 1;
    const entity kept[] = { zox_id(Stat), zox_id(Skill), zox_id(Item) };
    entity_array_d* sources = zox_children_collect(world, kind, zox_id(Stat));
    for (byte k = 0; k < 3; k++) {
        entity_array_d* children = zox_children_collect(world, pal, kept[k]);
        for (size_t i = 0; i < children->size; i++) {
            const entity child = children->data[i];
            if (zox_is_linked_any(world, child, PartDefinitionLink)) {
                continue;       // its body's own part: a body's made again each load, unsaved (parts/ins/user.c)
            }
            for (size_t j = 0; !k && j < sources->size; j++) {
                const entity base = zox_getp(world, child);
                if ((base == sources->data[j] || base == zox_getp(world, sources->data[j])) && !zox_is_linked_any(world, child, SavePrefabSource)) {
                    zox_link(world, child, SavePrefabSource, sources->data[j]);
                }
            }
            if (!zox_has(child, ID) || !zox_getv(child, ID)) {
                ok &= assign_entity_id(world, child) != 0;
            }
        }
        dispose_entity_array_d(children);
    }
    dispose_entity_array_d(sources);
    return ok;
}

// a newly caught one's journal begun; 0 if it can't be: it plays on unsaved, said once
byte pal_journal_begin(ecs* world, entity pal) {
    const entity owner = zox_get_link(world, pal, PalOwner), realm = zox_get_link(world, pal, RealmLink);
    char* folder = zox_valid(owner) && zox_valid(realm) ? pals_folder(world, owner) : NULL;
    if (!folder) {
        return 1;       // nowhere to
    }
    pal_kinds_saved(world, realm);
    byte ok = zox_mkdirs(folder);
    if (ok) {
        zox_add(pal, Saver);
        ok = pal_identify(world, pal);
    }
    if (ok) {
        char name[48];
        snprintf(name, sizeof(name), "%llu.journal", (unsigned long long) zox_getv(pal, ID));
        char* path = join_path(folder, name);
        ok = save_journal_bind(world, pal, path);
        free(path);
    }
    free(folder);
    return ok;
}

// a pal of its journal set up as any character of its kind (its body made again from its seed), put away till it's called
static void pal_restore(ecs* world, entity pal, entity owner, entity realm, entity terrain) {
    const entity kind = zox_getp(world, pal);
    const lint seed = zox_getv(pal, Seed);
    char name[64];
    const char* named = zox_has(kind, Villager) ? generate_name((uint) seed, name) : NULL;
    const byte out = zox_has(pal, PalSummoned);
    setup_character3(world, pal, kind, realm, terrain, seed, 0, 0, zox_getv(pal, Position3D), zox_getv(pal, Rotation3D), named);
    movement_lock(world, pal, movement_lock_chunk |
        (zox_has(pal, CharacterUnique) || zox_has(pal, SkeletonOwner) ? movement_lock_bounds : 0));
    zox_link(world, pal, PalOwner, owner);
    pal_ready(world, pal, 0);
    zox_add(pal, NpcKept);
    zox_setv(pal, DefaultBehaviour, zox_behaviour_follow);
    zox_remove(pal, PalSummoned);
    if (out) {
        zox_add(pal, PalCalled);        // out again once its owner's standing there (sys/journal.c)
    }
    zox_add(pal, PalIconWanted);
    pal_tree_enable(world, pal, 0);
}

// a player's pals back from their journals; how many
uint pals_load(ecs* world, entity player, entity realm, entity terrain) {
    char* folder = pals_folder(world, player);
    if (!folder) {
        return 0;
    }
    pal_kinds_saved(world, realm);
    size_t count = 0;
    uint loaded = 0;
    DirectoryEntry* entries = get_directory_entries(folder, &count);
    for (size_t i = 0; i < count; i++) {
        const char* dot = strrchr(entries[i].path, '.');
        if (!entries[i].directory && dot && !strcmp(dot, ".journal")) {
            const entity pal = save_journal_load(world, entries[i].path);
            const entity kind = pal ? zox_getp(world, pal) : 0;
            if (pal && kind && zox_has(pal, Seed)) {
                pal_restore(world, pal, player, realm, terrain);
                loaded++;
            } else {
                zox_loge("a pal's journal [%s] didn't load, it's kept", entries[i].path);
                if (pal) {
                    zox_delete(pal);
                }
            }
        }
        free(entries[i].path);
    }
    free(entries);
    free(folder);
    pals_slots_restore(world, player);
    return loaded;
}
