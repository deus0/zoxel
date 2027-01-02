static const byte mrpenguin_mode = 0;     // 1: every npc a penguin
// Spawns a realm's characters as prefabs (npc kinds), with their stats
//  - the player's come from the same helper, fill_character_base_stats, when it spawns (player_character_stats_system)
//  - every character's stats are made here once, instances copy them (no stats spawned per npc)
// a realm's critter kind of 4 models made from a vox file (source) by wave function collapse
//  - each variant its own box: a share of the source's, between size_min and size_max
static entity spawn_realm_critter_wfc(ecs* world, entity realm, entity prefab, const char* source_name, const char* name,
    uint seed, byte chance, float soul, float health, float3 size_min, float3 size_max)
{
    const entity source = string_hashmap_get(files_hashmap_voxes, new_string_data(source_name));
    if (!zox_valid(source)) {
        return 0;
    }
    const byte variants = 4;
    const float3 mutation = { 60, 40, 0.2f };   // hue turn, saturation added (whites tint), lighter or darker
    const entity nodegraph = spawn_model_nodegraph_wfc(world, realm, source, wfc_rules_all, size_min, size_max, mutation);
    const entity model = spawn_blueprint_models(world, realm, nodegraph, seed, name,
        zox_getv(source, NodeDepth), variants).x;
    const entity e = spawn_character3_meta(world, prefab, realm, seed, name, chance);
    zox_set_link(world, e, ModelLink, model);
    zox_add(e, Critter);
    link_hit_sound(world, e, realm, &hit_sound_flesh);
    if (!is_characters_instanced) {
        zox_add(e, CharacterUnique);
    }
    fill_character_base_stats(world, e, realm, soul, health, 0);
    zox_link(world, realm, CharacterLinks, e);
    return e;
}

// how much of their walk its people go about at (Stroll), theirs about 2 metres a second: about 1.1
#define villager_stroll 0.55f
#define oldie_speed 0.6f    // of its speed an elder has

// a kind wears a realm item (its WearLinks: parts' equip_worn_items), found by its name in the realm
static void kind_wears(ecs* world, entity realm, entity kind, const char* name) {
    const entity item = child_named(world, realm, zox_id(Item), name);
    if (zox_valid(item)) {
        zox_link(world, kind, WearLinks, item);
    }
}

// a kind wears the realm's items with a tag (a guard its plate set)
static void kind_wears_tagged(ecs* world, entity realm, entity kind, entity tag) {
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], Item) && zox_has_id(it.entities[i], tag)) {
                zox_link(world, kind, WearLinks, it.entities[i]);
            }
        }
    }
}

// guards (doc/design/towns.md): a villager kind in plate with a sword, a third of a town's people; its chance
static byte spawn_guard_kind(ecs* world, entity realm, uint seed) {
    const byte chance = 1;
    char name[64];
    generate_name(seed, name);
    const entity e = spawn_character3_meta(world, prefab_character3_skeleton_npc, realm, seed, name, chance);
    if (!e) {
        return 0;
    }
    zox_add(e, Villager);
    zox_add(e, Guard);
    zox_setv(e, Stroll, villager_stroll);
    kind_wears_tagged(world, realm, e, zox_id(Plate));
    kind_wears_tagged(world, realm, e, zox_id(Sword));  // on its back
    Genes genes = person_genes();       // muscular, not heavy, upright
    gene_narrow(&genes, "muscle", 0.6f, 1);
    gene_narrow(&genes, "fat", 0, 0.5f);
    gene_narrow(&genes, "hunch", 0, 0);
    gene_narrow(&genes, "nose length", 1.5f, 3);    // a longer one stands out of its helm
    kind_genes(world, e, &genes);
    link_hit_sound(world, e, realm, &hit_sound_flesh);
    fill_character_base_stats(world, e, realm, 8, 24, 0);     // its town raises it (npcs/sys/spawn.c)
    zox_link(world, realm, CharacterLinks, e);
    return chance;
}

// elders: one a town, on its square (npcs/sys/elder.c), never rolled as others are (chance 0); hunched, its skin darker,
//  slowed for good by its age (its oldie debuff): walking, fleeing or fighting
static void spawn_elder_kind(ecs* world, entity realm, uint seed) {
    const char* wears[] = { "robe", "robe skirt", "sandals", "hood", "cane" };
    const entity e = spawn_character3_meta(world, prefab_character3_skeleton_npc, realm, seed, "elder", 0);
    if (!e) {
        return;
    }
    zox_add(e, Villager);
    zox_add(e, Elder);
    Genes genes = person_genes();       // all of a look: old
    gene_narrow(&genes, "height", 1.7f, 1.7f);
    gene_narrow(&genes, "muscle", 0.1f, 0.4f);
    gene_narrow(&genes, "fat", 0.1f, 0.5f);
    gene_narrow(&genes, "hunch", 1, 1);
    gene_narrow(&genes, "arms", 1, 1);
    gene_narrow(&genes, "skin shade", 0.72f, 0.72f);
    gene_narrow(&genes, "eye colour", 0, 0);
    person_genes_plain_face(&genes);
    kind_genes(world, e, &genes);
    zox_add(e, LeansOnHeld);
    zox_setv(e, Stroll, villager_stroll);
    zox_setv(e, WalkStride, 0.75f);
    for (byte i = 0; i < sizeof(wears) / sizeof(*wears); i++) {
        kind_wears(world, realm, e, wears[i]);
    }
    const entity speed = get_realm_stat_by_id(world, realm, zox_id(StatSpeed));
    if (zox_valid(speed)) {
        zox_link(world, e, BornDebuffLinks, spawn_realm_debuff_stat(world, realm, "oldie", speed, oldie_speed, 0,
            (color) { 150, 140, 125, 255 }));
    }
    set_ZoxName(world, e, "elder");
    link_hit_sound(world, e, realm, &hit_sound_flesh);
    fill_character_base_stats(world, e, realm, 8, 24, 0);
    zox_link(world, realm, CharacterLinks, e);
}

// merchants: a kind each a suit there is (spawn_realm_suits), so as rich as its dye (its rarity), a shop's town picks which;
//  never rolled (chance 0), well fed
static void spawn_merchant_kinds(ecs* world, entity realm, uint seed) {
    const char* names[] = { "village merchant", "town merchant", "city merchant" };
    const char* wears[] = { "coat", "waistcoat", "trousers" };
    for (byte i = 0; i < 3; i++) {
        const byte tier = suit_worst_dye + i;
        const entity dye = find_dye(world, realm, tier);
        const entity e = dye ? spawn_character3_meta(world, prefab_character3_skeleton_npc, realm, seed + i, names[i], 0) : 0;
        if (!e) {
            continue;
        }
        zox_add(e, Villager);
        zox_add(e, Merchant);
        zox_add_id(e, rarity_tag(tier));
        Genes genes = person_genes();
        gene_narrow(&genes, "muscle", 0, 0.3f);
        gene_narrow(&genes, "fat", 0.7f, 1);
        gene_narrow(&genes, "hunch", 0, 0.1f);
        person_genes_plain_face(&genes);        // its monocle sits on an eye
        kind_genes(world, e, &genes);
        zox_setv(e, Stroll, villager_stroll);
        for (byte j = 0; j < 3; j++) {
            char name[64];
            ore_thing_name(world, dye, wears[j], name, sizeof(name));
            kind_wears(world, realm, e, name);
        }
        kind_wears(world, realm, e, "good shoes");
        kind_wears(world, realm, e, "monocle");
        set_ZoxName(world, e, names[i]);
        link_hit_sound(world, e, realm, &hit_sound_flesh);
        fill_character_base_stats(world, e, realm, 4, 14, 0);
        zox_link(world, realm, CharacterLinks, e);
    }
}

#define zoxel_person_chance 1    // each of the people: a common villager is 2, a guard 1
// a kind for each of the realm's people (spawn_people_bodies), by its name: villagers met as often as a guard, or summoned
static void spawn_people_kinds(ecs* world, entity realm, uint seed) {
    entity_array_d* sets = zox_children_collect(world, realm, zox_id(BodySet));
    for (size_t i = 0; i < sets->size; i++) {
        const entity e = spawn_character3_meta(world, prefab_character3_skeleton_npc, realm, seed + i, zox_getv(sets->data[i], ZoxName), zoxel_person_chance);
        if (!e) {
            continue;
        }
        zox_add(e, Villager);
        zox_link(world, e, BodySetLink, sets->data[i]);
        people_clothes_slots(world, sets->data[i]);
        if (sets->data[i] == child_named(world, realm, zox_id(BodySet), "eve")) {
            kind_wears(world, realm, e, "skirt");
        }
        zox_setv(e, Stroll, villager_stroll);
        set_ZoxName(world, e, zox_getv(sets->data[i], ZoxName));
        link_hit_sound(world, e, realm, &hit_sound_flesh);
        fill_character_base_stats(world, e, realm, 4, 14, 0);
        zox_link(world, realm, CharacterLinks, e);
    }
    dispose_entity_array_d(sets);
}

#define ghost_alpha 0.3f   // a ghost's body: faint

void character3_realm_spawn_system(iter* it) {
    zox_sys_on_begin();
    byte is_add_stats = 1;
    byte character_depth = body_parts_depth();
    uint seed_shift = 36936;
    char character_name[64];
    // uint inner_seed_shift = 33;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    zox_sys_in(Seed);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        zox_sys_i(Seed, seed);
        generate_step_end(world, e, zox_id(GenerateCharacters), counter);
        uint character_seed = seed->value + seed_shift;
        entity prefab_character = prefab_character3_npc;
        // add our skeleton prefab
        if (!zox_no_humanoids) {
            // made before the villager, the last villager kind its common one
            spawn_guard_kind(world, e, character_seed + 1);
            spawn_elder_kind(world, e, character_seed + 2);
            spawn_merchant_kinds(world, e, character_seed + 3);
            spawn_people_kinds(world, e, character_seed + 6);
            byte chance = 2;
            generate_name(character_seed, character_name);
            entity e2 = spawn_character3_meta(
                world,
                prefab_character3_skeleton_npc,
                e,
                character_seed,
                character_name, // "Boney",
                chance);
            if (!e2) {
                zox_loge("Boney failed to spawn");
                continue;
            }
            zox_add(e2, Villager);
            Genes genes = person_genes();
            kind_genes(world, e2, &genes);
            zox_setv(e2, Stroll, villager_stroll);
            link_hit_sound(world, e2, e, &hit_sound_flesh);
            if (is_add_stats) {
                fill_character_base_stats(world, e2, e, 4, 14, 0);
            }
            // Generate Name
            char name[64];
            generate_name(character_seed, name);
            set_ZoxName(world, e2, name);
            // Links
            zox_link(world, e, CharacterLinks, e2);
            character_seed += seed_shift;
            // a ghost (doc/design/ghosts.md): XR's while its body's down, never spawned (a ghost monster: Monster too)
            const entity ghost = spawn_character3_meta_ghost(world, prefab_character3_skeleton_npc, e, character_seed,
                "ghost", ghost_alpha, realm_color(world, e, (theme_pick) theme_pick_ghost));
            link_hit_sound(world, ghost, e, &hit_sound_ghost);   // an airy hollow breath, no grunt
            Genes shades = person_genes();      // any build, else as anyone
            gene_narrow(&shades, "height", 1.7f, 1.7f);
            gene_narrow(&shades, "hunch", 0, 0);
            gene_narrow(&shades, "arms", 1, 1);
            gene_narrow(&shades, "skin shade", 1, 1);
            kind_genes(world, ghost, &shades);
            zox_link(world, e, CharacterLinks, ghost);
            character_seed += seed_shift;
        }
        // SLIMES
        // TODO: Spawn one blueprint and just use that
        byte slime_types = 1;
        byte variants = 4;
        byte generated_chance = slime_types > 0 ?
            65 / slime_types :
            0;
        entity slime_nodegraph = spawn_model_nodegraph_slime(world, e);
        //entity cookie_nodegraph = spawn_model_nodegraph_cookie(world, e);
        for (int j = 0; j < slime_types; j++) {
            // lint inner_character_seed = character_seed;
            entity nodegraph = slime_nodegraph;
            /*if (j == 0) {
                nodegraph = cookie_nodegraph;
            } else {
                nodegraph = slime_nodegraph;
            }*/
            // a see through shell round a solid core (models/ins/slime.c), its gel kept with the models
            const entity gel = spawn_vox_material_see_through(world, slime_gel_alpha);
            const model_materials materials = { slime_material_ids, 3, gel };
            entity model = spawn_blueprint_models_materials(
                world,
                e,
                nodegraph,
                character_seed,
                "slem",
                character_depth,
                variants,
                &materials,
                vox_scale_at(character_depth)).x;
            if (zox_valid(model)) {
                zox_set_parent(world, gel, model);
            }
            if (!zox_valid(model)) {
                zox_loge("realm has invalid model [%i]",
                    j);
                continue;
            }
            zox_add(model, ModelCharacter);
            byte chance = generated_chance;
            char character_name[64];
            generate_name(character_seed, character_name);
            entity e2 = spawn_character3_meta(
                world,
                prefab_character,
                e,
                character_seed,
                character_name,
                chance);
            if (!e2) {
                zox_loge("Generated Character Failed");
                continue;
            }
            zox_set_link(world, e2, ModelLink, model);
            zox_add(e2, CharacterSlime);
            zox_add(e2, Monster);
            link_hit_sound(world, e2, e, &hit_sound_slime);
            // NOTE: Unique characters clone their model, otherwise they instance it
            if (!is_characters_instanced) {
                zox_add(e2, CharacterUnique);
            }
            // Generate Name
           // set_ZoxName(world, e2, name);
            // Links
            zox_link(world, e, CharacterLinks, e2);
            // NOTE: This crashes it
            // ecs_defer_end(world);
            if (is_add_stats) {
                fill_character_base_stats(world, e2, e, 2, 8, 0);
            }
            // ecs_defer_begin(world);
            character_seed += seed_shift;
        }
        const entity jelly = spawn_realm_jelly(world, e, prefab_character, character_seed);
        if (is_add_stats) {
            fill_character_base_stats(world, jelly, e, 1, 6, 0);
        }
        character_seed += seed_shift;
        const entity chicken_head = child_named(world, e, zox_id(Head), "chicken head");
        // what a chicken drops, a cube one (chook) too
        const entity chicken_loot = chicken_head ? spawn_loot_group(world, e, "chicken loot") : 0;
        if (chicken_loot) {
            spawn_loot(world, chicken_loot, chicken_head, 10, 1);
        }
        // Spawn our Vox Files
        int count = 5; // count of below array
        char* vox_names[] = {
            "slime",
            "chicken",
            "mrpenguin",
            "bob",
            "bigmrpenguin"
        };
        // 30% are premades
        byte chances[] = { 10, 10, 4, 4, 2 };
        byte souls[] = { 1, 1, 2, 1, 3 };
        byte healths[] = { 6, 4, 8, 6, 12 };
        if (mrpenguin_mode) {
            for (int j = 0; j < 5; j++) chances[j] = 0;
            chances[4] = 100;
        }
        for (int j = 0; j < count; j++) {
            const char* name = vox_names[j];
            entity model = string_hashmap_get(files_hashmap_voxes, new_string_data(name));
            if (!zox_valid(model)) {
                continue;
            }
            // can choose here properties for spawning
            byte chance = chances[j];
            entity e2 = spawn_character3_meta(
                world,
                prefab_character,
                e,
                character_seed,
                name,
                chance);
            // Set Names
            // zox_set_name(e2, name); // assuming name is
            // set_ZoxName(world, e2, name);
            // Links unique to the ecs world
            zox_set_link(world, e2, ModelLink, model);
            link_hit_sound(world, e2, e, strcmp(name, "slime") ? &hit_sound_flesh : &hit_sound_slime);
            if (!strcmp(name, "slime")) {
                zox_add(e2, Monster);
            } else {
                zox_add(e2, Critter);
                if (chicken_loot && !strcmp(name, "chicken")) {
                    zox_set_link(world, e2, LootLink, chicken_loot);
                }
            }
            if (!is_characters_instanced) {
                zox_add(e2, CharacterUnique);
            }
            float soul_value = (float)(souls[j]);
            float health = (float)(healths[j]);
            if (is_add_stats) {
                fill_character_base_stats(world, e2, e, soul_value, health, 0);
            }
            zox_link(world, e, CharacterLinks, e2);
            character_seed += seed_shift;
        }
        // critters made by wave function collapse from vox files (a blueprint, its 4 variants each one)
        const byte wfc_chance = mrpenguin_mode ? 0 : 10;
        const entity chook = spawn_realm_critter_wfc(world, e, prefab_character, "chicken", "chook", character_seed,
            wfc_chance, 1, 4, (float3) { 0.9f, 0.8f, 0.8f }, (float3) { 1.3f, 1.2f, 1.4f });
        if (chook) {
            if (chicken_loot) {
                zox_set_link(world, chook, LootLink, chicken_loot);
            }
        }
        character_seed += seed_shift;
        // No shorter than the source: its face on top needs the room.
        spawn_realm_critter_wfc(world, e, prefab_character, "mrpenguin", "pengu", character_seed, wfc_chance, 2, 8,
            (float3) { 0.9f, 1, 0.8f }, (float3) { 1.3f, 1.25f, 1.4f });
        character_seed += seed_shift;
        zox_logv("Realm [characters] [X] spawned");
    }
    zox_sys_on_end();
} zoxd_system(character3_realm_spawn_system);

// a realm starts generating (core Generating): its characters are work to do
void realm_characters_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateCharacters));
}
