#define zoxel_cane_length 30    // in the gear's blueprint voxels, its hand to the ground


// NOTE: Something disposes of Model when Realm Dies
//  - We clone the model here otherwise it crashes on second Realm spawn (reload game)
entity spawn_realm_model_item_filename(
    ecs* world,
    entity realm,
    const char* name,
    const char* vox_name,
    byte slot)
{
    entity model_base = string_hashmap_get(
        files_hashmap_voxes,
        new_string_data(vox_name));
    if (!zox_valid(model_base)) {
        zox_log("Model [%s] Not Found", vox_name);
        return 0;
    }
    byte model_depth = zox_getv(model_base, MaxRenderDepth);
    if (body_limb_depth() < model_depth) {
        model_depth = body_limb_depth();
    }
    // NOTE: Texture bakes from the voxels, reduced to model_depth
    entity vox = get_model_vox(world, model_base);
    if (!zox_valid(vox)) {
        zox_log("Model [%s] has no Vox Model", vox_name);
        return 0;
    }
    // Spawn Texture
    entity texture = spawn_texture_from_vox(
        world,
        vox,
        model_icon_size(model_depth),
        direction_front);
    zox_set_unique_name(texture, vox_name);
    zox_set_parent(world, texture, realm);
    // Spawn Item
    entity e2 = spawn_realm_item_equip(
        world,
        realm,
        model_base,     // its file's own: a copy has no meshes, dropped it was a cube
        texture,
        name,
        slot);
    zox_setv(e2, PartCoarser, 1);
    return e2;
}

// the size in body voxels of a realm part, from its blueprint scale (src/characters/sys/body_parts.c)
//  - a fill spans its blueprint size and one, parts at the limbs' depth (body_limb_depth) are half that, the chest's all of it
static inline byte3 body_part_voxels(float3 scale, byte half) {
    const byte3 size = byte3_add(byte3_scale3f(byte3_single(octree_size(nodegraph_max_depth)), scale), byte3_single(1));
    return half ? (byte3) { (size.x + 1) / 2, (size.y + 1) / 2, (size.z + 1) / 2 } : size;
}

// the realm's cloth and trim colours for a piece of gear, from its seed, against the realm's skin (realm_skin_hsv):
//  dull (low saturation), a hue away from the skin's, light on dark skin and dark on light, the trim the cloth's hue
//  the other way (it stands out from it)
static inline void realm_gear_colors(lint realm_seed, lint seed, color* cloth, color* trim) {
    const float3 skin = realm_skin_hsv(realm_seed);
    const float hue = fmodf(skin.x + seed_range(seed, 120, 240), 360);
    const byte light = skin.z < 44;
    const float value = light ? seed_range(seed * 3, 50, 62) : seed_range(seed * 3, 20, 32);
    *cloth = color_rgb_to_color(hsv_to_color_rgb((float3) { hue, seed_range(seed * 5, 14, 30), value }));
    *trim = color_rgb_to_color(hsv_to_color_rgb((float3) { hue, seed_range(seed * 7, 10, 22), light ? value - 22 : value + 22 }));
}

// the realm's wood for what's held or worn: a hue like the skin's turned across from it, so it stands out
static inline float3 realm_worn_wood_hsv(ecs* world, entity realm) {
    float3 wood = color_rgb_to_hsv(color_to_color_rgb(realm_color(world, realm, (theme_pick) theme_pick_wood)));
    const float apart = fabsf(fmodf(wood.x - realm_skin_hsv(zox_getv(realm, Seed)).x + 540, 360) - 180);
    wood.x = apart < 60 ? fmodf(wood.x + 180, 360) : wood.x;
    return wood;
}

// undyed cloth, its belt and folds darker: pale on any skin, a little of the wood's hue
static inline void realm_undyed_colors(ecs* world, entity realm, lint seed, color* cloth, color* trim) {
    const float hue = realm_worn_wood_hsv(world, realm).x;
    *cloth = color_rgb_to_color(hsv_to_color_rgb((float3) { hue, seed_range(seed * 5, 12, 20), seed_range(seed * 3, 74, 82) }));
    *trim = color_rgb_to_color(hsv_to_color_rgb((float3) { hue, seed_range(seed * 7, 22, 34), seed_range(seed * 3, 50, 58) }));
}

// cubey gear, from blueprints at the chest's depth (body_parts.c), so its voxels line up with the body's
static inline entity2 spawn_realm_gear(ecs* world, entity realm, lint seed, const char* name, byte slot_type, entity blueprint) {
    return spawn_realm_item_equip_blueprint(world, realm, seed, body_parts_depth(), name, slot_type, blueprint, 0, NULL);
}

// a skirt from the file called that, its kind's alone (WearLinks): not one of the shorts anyone is made in
static void spawn_realm_skirt(ecs* world, entity realm, lint seed, const char* name, color cloth, color trim) {
    const entity graph = find_item_graph(world, name);
    if (!graph) {
        zox_loge("no file for a [%s]", name);
        return;
    }
    const GraphColor colors[] = { { "trim", trim } };
    spawn_realm_cloth(world, realm, seed, name, zox_slot_shorts, graph, &cloth, colors, 1, 0, NULL);
}

// an elder's robe: its top a blueprint a build, fitted to it alone (gear_builds_spawn), its skirt a cloth file
//  - its kind's alone (WearLinks), not for anyone to wear
static void spawn_realm_robe(ecs* world, entity realm, lint seed, color cloth, color trim) {
    const byte margin = 1;
    const byte3 chest_nsize = byte3_scale3f(byte3_single(octree_size(nodegraph_max_depth)), player_chest_scale);
    // the shoulders, where they sit on it (character_body_spawn_system): centred, then up and dug in
    const byte3 shoulder_size = body_part_voxels((float3) { 0.6f, 0.4f, 0.4f }, 1);
    const byte3 bicep_size = body_part_voxels((float3) { 0.36f, 0.52f, 0.36f }, 1);
    entity blueprints[zoxel_body_builds_count];
    for (byte b = 0; b < zoxel_body_builds_count; b++) {
        chest_blob blobs[chest_blobs_count];
        get_chest_blobs(chest_nsize, zoxel_body_builds[b], blobs);
        const byte chest_width = 2 * blobs[2].radius.x + 1;
        const byte chest_height = blobs[1].center.y + blobs[1].radius.y + 1;
        const byte shoulder_y = body_shoulder_offset_y() + (chest_height - shoulder_size.y) / 2;
        // out past the chest to the shoulder's tip (capped, it fits in its blueprint)
        const byte max_reach = (octree_size(nodegraph_max_depth) - chest_width - 2 * margin) / 2;
        blueprints[b] = spawn_blueprint_robe(world, chest_nsize, shoulder_size, shoulder_y, nodegraph_max_depth, cloth, trim, margin,
            byte_min(shoulder_size.x - body_shoulder_dig, max_reach), bicep_size.y / 3, &zoxel_body_builds[b]);
    }
    const entity2 robe = spawn_realm_gear(world, realm, seed, "robe", zox_slot_shirt, blueprints[0]);
    gear_builds_spawn(world, robe.y, realm, blueprints, body_parts_depth(), seed, zoxel_body_builds, zoxel_body_builds_count);
    spawn_realm_skirt(world, realm, seed, "robe skirt", cloth, trim);
}

// realm shoes: one shoe, worn on each foot, its toe as tall as the foot, its heel a voxel up the ankle
entity spawn_realm_shoes(ecs* world, entity realm, const char* name, lint seed_shift, byte margin) {
    const byte3 foot_size = body_part_voxels(player_foot_scale, 1);
    const byte height = foot_size.y + 1;
    const lint seed = zox_getv(realm, Seed) * seed_shift;
    color cloth, trim;
    realm_gear_colors(zox_getv(realm, Seed), seed, &cloth, &trim);
    const entity blueprint = spawn_blueprint_shoe(world, realm, foot_size, nodegraph_max_depth, cloth, trim, margin, height);
    const entity shoes = spawn_realm_gear(world, realm, seed, name, zox_slot_shoes, blueprint).x;
    zox_add(shoes, Shoes);
    return shoes;
}

// a metal's trim (a plate's rims, a sword's guard): its colour darker
static inline color ore_trim_color(color metal) {
    return color_multiply_float(metal, 0.6f);
}

// a plate piece of a set: its blueprint (spawn_blueprint_plate) a size over its part, named "<metal> <piece>"
static inline entity spawn_realm_plate(ecs* world, entity realm, lint seed, entity ore, const char* piece,
    byte slot_type, byte3 size, byte bevel, byte rims, color colour, color trim)
{
    char name[64];
    ore_thing_name(world, ore, piece, name, sizeof(name));
    const entity blueprint = spawn_blueprint_plate(world, size, bevel, rims, nodegraph_max_depth, colour, trim);
    const entity e = spawn_realm_gear(world, realm, seed, name, slot_type, blueprint).x;
    zox_add(e, Plate);
    char key[48];
    ore_thing_key(world, ore, piece, key, sizeof(key));
    zox_set_persistent_name(world, e, key);
    thing_made_of(world, e, ore);
    return e;
}

// a plate armour set (doc/design/items.md) of an ore's metal: a piece a slot, fitted to the part it covers (a margin
//  round its blueprint size), the ore's colour, its trim darker; any ore makes the same set
void spawn_realm_plate_set(ecs* world, entity realm, entity ore, lint seed) {
    const color colour = zox_getv(ore, Color);
    const color trim = ore_trim_color(colour);
    const byte m = 2;   // a voxel's gap each side
    const byte3 head = body_part_voxels(player_head_scale, 1);
    const byte3 chest = body_part_voxels(player_chest_scale, 0);
    const byte3 shoulder = body_part_voxels(player_shoulder_scale, 1);
    const byte3 hand = body_part_voxels(player_hand_scale, 1);
    const byte3 calf = body_part_voxels(player_calf_scale, 1);
    const byte3 foot = body_part_voxels(player_foot_scale, 1);
    const byte3 thigh = body_part_voxels(player_thigh_scale, 1);
    const byte3 bicep = body_part_voxels(player_bicep_scale, 1);
    const byte3 forearm = body_part_voxels(player_forearm_scale, 1);
    // the helm a dome down over the head's sides two thirds of the way (its own offset down from where a hat sits),
    //  the gauntlets up over the wrists, the greaves two thirds up the shins, the sabatons a voxel over the feet, the
    //  rerebraces over the upper arms, the vambraces two thirds up the forearms, the cuisses three quarters up the thighs
    const byte helm_down = (2 * head.y) / 3;
    //  open at the face: the eyes and mouth seen, a brow over them
    char helm_name[64];
    ore_thing_name(world, ore, "helm", helm_name, sizeof(helm_name));
    const entity helm = spawn_realm_gear(world, realm, seed, helm_name, zox_slot_hat, spawn_blueprint_plate_open(world,
        (byte3) { head.x + m, helm_down + 2, head.z + m }, 2, 1, nodegraph_max_depth, colour, trim,
        (byte2) { head.x - 4, helm_down - 3 })).x;
    zox_setv(helm, ItemOffset, ((int3) { 0, zoxel_hat_offset() - helm_down, 0 }));
    zox_add(helm, Plate);
    char helm_key[48];
    ore_thing_key(world, ore, "helm", helm_key, sizeof(helm_key));
    zox_set_persistent_name(world, helm, helm_key);
    thing_made_of(world, helm, ore);
    spawn_realm_plate(world, realm, seed + 1, ore, "cuirass", zox_slot_armour,
        (byte3) { chest.x + m, chest.y, chest.z + m }, 2, 3, colour, trim);
    spawn_realm_plate(world, realm, seed + 2, ore, "pauldron", zox_slot_shoulder_guard,
        (byte3) { shoulder.x + m, shoulder.y + 1, shoulder.z + m }, 2, 1, colour, trim);
    spawn_realm_plate(world, realm, seed + 3, ore, "gauntlet", zox_slot_gloves,
        (byte3) { hand.x + m, hand.y + 2, hand.z + m }, 1, 2, colour, trim);
    spawn_realm_plate(world, realm, seed + 4, ore, "greave", zox_slot_leg_guard,
        (byte3) { calf.x + m, (2 * calf.y) / 3, calf.z + m }, 1, 3, colour, trim);
    spawn_realm_plate(world, realm, seed + 5, ore, "sabaton", zox_slot_shoes,
        (byte3) { foot.x + m, foot.y + 1, foot.z + m }, 1, 1, colour, trim);
    spawn_realm_plate(world, realm, seed + 6, ore, "rerebrace", zox_slot_arm_guard,
        (byte3) { bicep.x + m, bicep.y, bicep.z + m }, 1, 3, colour, trim);
    spawn_realm_plate(world, realm, seed + 7, ore, "vambrace", zox_slot_bracer,
        (byte3) { forearm.x + m, (2 * forearm.y) / 3, forearm.z + m }, 1, 3, colour, trim);
    spawn_realm_plate(world, realm, seed + 8, ore, "cuisse", zox_slot_thigh_guard,
        (byte3) { thigh.x + m, (3 * thigh.y) / 4, thigh.z + m }, 1, 3, colour, trim);
}

// a sword of each of the realm's ores (doc/design/items.md Swords), "<ore> sword": its blade the ore's colour, its
//  guard and pommel its trim, its grip the realm's wood; held in the hand from the action bar like any item
void spawn_realm_swords(ecs* world, entity realm, lint seed) {
    const entity slash = child_named(world, realm, zox_id(Skill), "slash");
    const color grip = realm_color(world, realm, (theme_pick) theme_pick_wood);
    const byte depth = block_model_depth();
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity ore = it.entities[i];
            if (!zox_has(ore, BlockOre)) {
                continue;
            }
            char name[48];
            ore_thing_name(world, ore, "sword", name, sizeof(name));
            const color metal = zox_getv(ore, Color);
            // a blade 20 long, 4 wide, a guard 10 across, a grip 6 long (in the graph's 32)
            const entity graph = spawn_model_nodegraph_sword(world, realm, 20, 4, 10, 6, metal, ore_trim_color(metal),
                grip);
            const entity model = spawn_blueprint_models(world, realm, graph, seed + i, name, depth, 1).y;
            // worn on the back, its skill (slash) on the action bar draws it into the hand, held by its grip
            const entity sword = spawn_item_model(world, prefab_item_active, realm, name, model, depth);
            zox_add(sword, Sword);
            zox_setv(sword, PartCoarser, 0);
            zox_add(sword, EquipItem);  // put back on by hand (the gear window)
            char key[48];
            ore_thing_key(world, ore, "sword", key, sizeof(key));
            zox_set_persistent_name(world, sword, key);
            thing_made_of(world, sword, ore);
            zox_setv(sword, ItemOffset, sword_grip_offset(20, 6));
            zox_setv(sword, SlotType, zox_slot_held);
            zox_setv(sword, WarmupTime, 0.6f);   // its draw from the back (actions/fun/wield.c)
            if (zox_valid(slash)) {
                zox_link(world, sword, WieldSkill, slash);
            }
            zox_setv(sword, CooldownTime, 0.5f);
            zox_setv(sword, SwingTime, 0.5f);
        }
    }
}

// what an elder wears: a robe of undyed cloth over one shoulder, its skirt to the knees, sandals, the same cloth
//  up over its head as a hood, a cane of its wood
#define elder_robe_seed 6131
static void spawn_realm_elder_gear(ecs* world, entity realm, lint seed) {
    color cloth, trim;
    realm_undyed_colors(world, realm, zox_getv(realm, Seed) * elder_robe_seed, &cloth, &trim);     // the robe's
    const byte3 head = body_part_voxels(player_head_scale, 1);
    const byte down = head.y + hood_under;
    const entity hood = spawn_realm_gear(world, realm, seed, "hood", zox_slot_hat, spawn_blueprint_hood(world,
        (byte3) { head.x, down + 2, head.z + 1 + hood_back }, (byte2) { head.x - 5, head.y - 4 }, hood_under + 3, nodegraph_max_depth, cloth, trim)).x;
    zox_setv(hood, ItemOffset, ((int3) { 0, zoxel_hat_offset() - down, -hood_back / 2 }));
    const color wood = color_rgb_to_color(hsv_to_color_rgb(realm_worn_wood_hsv(world, realm)));
    const entity cane = spawn_realm_gear(world, realm, seed + 1, "cane", zox_slot_held,
        spawn_blueprint_cane(world, zoxel_cane_length, nodegraph_max_depth, wood, ore_trim_color(wood))).x;
    zox_setv(cane, ItemOffset, ((int3) { 0, (cane_wide - zoxel_cane_length) / 2, 0 }));
    spawn_realm_robe(world, realm, zox_getv(realm, Seed) * elder_robe_seed, cloth, trim);
    const byte3 foot = body_part_voxels(player_foot_scale, 1);
    spawn_realm_gear(world, realm, seed + 2, "sandals", zox_slot_shoes, spawn_blueprint_sandal(world, foot, nodegraph_max_depth,
        ore_trim_color(wood), wood, 1, foot.y));
}

#include "suits.c"

// eyewear of the realm's gold, fitted to a head's eyes: a monocle over one, its chain down by the jaw, and glasses
static void spawn_realm_eyewear(ecs* world, entity realm, lint seed) {
    const byte3 head = byte3_scale3f(byte3_single(octree_size(nodegraph_max_depth)), player_head_scale);
    const byte chain = 3, arms = head.z / 4;
    const color gold = realm_color(world, realm, (theme_pick) theme_pick_gold);
    for (byte lenses = 1; lenses <= 2; lenses++) {
        const entity e = spawn_realm_gear(world, realm, seed + lenses, lenses == 1 ? "monocle" : "glasses", zox_slot_face,
            spawn_blueprint_eyewear(world, head, lenses, chain, arms, nodegraph_max_depth, gold, ore_trim_color(gold))).x;
        zox_setv(e, ItemOffset, eyewear_offset(head, lenses, chain, arms));
    }
}

// a head to swap for one's own (the Head slot, a hat over it), made from the head item, so after the body parts
//  (GenerateBodies)
static void spawn_realm_chicken_head(ecs* world, entity realm) {
    const entity head_item = child_named(world, realm, zox_id(Head), "head");
    const entity head = head_item ? zox_get_link(world, head_item, ModelLink) : 0;
    const entity chicken = string_hashmap_get(files_hashmap_voxes, new_string_data("chicken"));
    const entity detail = zox_valid(chicken) ? get_model_vox(world, chicken) : 0;
    if (!zox_valid(head) || !zox_valid(detail)) {
        return;
    }
    const entity blueprint = spawn_blueprint_chicken_head(world, realm, head, detail);
    const entity2 item = spawn_zoxel_body_part(world, realm, zox_getv(realm, Seed), zox_getv(head, NodeDepth),
        "chicken head", zox_slot_head, blueprint, player_head_scale, 0);
    zox_add(item.x, Head);
}

// a realm's everyday clothes: an item for each cloth file that says its slot (res/graphs/clothes), for anyone to wear
//  - the plain one, called as its slot, first: it's what players wear
//  - its cloth and trim of the realm's own colours for gear, by its name; what else it has as its file says
void spawn_realm_clothes(ecs* world, entity realm) {
    const lint realm_seed = zox_getv(realm, Seed);
    int count;
    NamedGraph* graphs = collect_graph_files(world, zox_id(ItemGraph), &count);
    for (byte plain = 2; plain-- > 0;) {
        for (int i = 0; i < count; i++) {
            const byte slot = zox_has(graphs[i].graph, SlotType) ? zox_getv(graphs[i].graph, SlotType) : 0;
            const char* name = graphs[i].name;
            if (!slot || plain != (!strcmp(name, "shirt") || !strcmp(name, "shorts"))) {
                continue;
            }
            const lint seed = seed_of(realm_seed, name, 0);
            color cloth;
            GraphColor trim = { .label = "trim" };
            realm_gear_colors(realm_seed, seed, &cloth, &trim.value);
            const entity e = spawn_realm_cloth(world, realm, seed, name, slot, graphs[i].graph, &cloth, &trim, 1, 0, NULL);
            if (slot == zox_slot_shirt) {
                zox_add(e, Shirt);
            } else if (slot == zox_slot_shorts) {
                zox_add(e, Shorts);
            }
        }
    }
    free(graphs);
    const lint seed = seed_of(realm_seed, "skirt", 0);
    color cloth, trim;
    realm_gear_colors(realm_seed, seed, &cloth, &trim);
    spawn_realm_skirt(world, realm, seed, "skirt", cloth, trim);
    spawn_realm_shoes(world, realm, "shoes", 7789, 1);
}

// a realm's gear: hats from vox files, clothes, plate and swords by graphs
void equips_realm_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        generate_step_end(world, e, zox_id(GenerateGear), counter);
        {
            entity hatty = spawn_realm_model_item_filename(
                world,
                e,
                "hatty",
                "hatty",
                zox_slot_hat);
            zox_add(hatty, Hat);
        }
        {
            entity fancyhat = spawn_realm_model_item_filename(
                world,
                e,
                "magician hat",
                "cavalier_hat",
                zox_slot_hat);
            zox_add(fancyhat, Hat);
        }
        {
            entity tophat = spawn_realm_model_item_filename(
                world,
                e,
                "top hat",
                "top_hat",
                zox_slot_hat);
            zox_add(tophat, Hat);
            // worn: +3 strength, +2 agility (the cookie collector's reward)
            spawn_stat_attribute(world, tophat, child_named(world, e, zox_id(Stat), "strength"), 3);
            spawn_stat_attribute(world, tophat, child_named(world, e, zox_id(Stat), "agility"), 2);
        }
        spawn_realm_clothes(world, e);
        // plate armour of the realm's commonest ore (its base metal, its basest coin's), after the clothes: a realm's
        //  first of a type is what's worn
        entity ore;
        if (realm_coin_ores(world, e, &ore, 1)) {
            spawn_realm_plate_set(world, e, ore, zox_getv(e, Seed) * 9431);
        }
        spawn_realm_swords(world, e, zox_getv(e, Seed) * 7121);
        spawn_realm_elder_gear(world, e, zox_getv(e, Seed) * 6143);
        spawn_realm_suits(world, e, zox_getv(e, Seed) * 5393);
        spawn_realm_eyewear(world, e, zox_getv(e, Seed) * 5407);
        zox_logv("Realm [bodys] [X] spawned.");
    }
    zox_sys_on_end();
} zoxd_system(equips_realm_spawn_system);

// a realm starts generating (core Generating): its gear is work to do
void realm_gear_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateGear));
}

// a realm's parts made from its body parts: the chicken head, a head's model with a chicken's
void part_gear_realm_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        generate_step_end(world, e, zox_id(GeneratePartGear), counter);
        spawn_realm_chicken_head(world, e);
    }
    zox_sys_on_end();
} zoxd_system(part_gear_realm_spawn_system);

// a realm starts generating (core Generating): its body parts' gear is work to do
void realm_part_gear_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GeneratePartGear));
}

// each villager's outfit comes from its own seed, independently of spawn order and the global random stream
void character_npc_equips_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GenerateCharacter);
    zox_sys_in(Seed);
    zox_sys_out(BodyDirty);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(GenerateCharacter, state);
        zox_sys_i(Seed, seed);
        zox_sys_o(BodyDirty, dirty);
        if (state->value != zox_dirty_end) {
            continue;
        }
        const entity realm = zox_get_link(world, e, RealmLink);
        const entity chest_slot = zox_get_child_by_id(world, e, zox_id(Body));
        if (!zox_valid(realm) || !zox_valid(chest_slot)) {
            continue;
        }
        // people grown whole: half in a vest and shorts, half bare, so their bodies are seen as well as how clothes sit on them
        const entity kind = zox_get_prefab(world, e);
        const byte grown = zox_valid(kind) && zox_get_link(world, kind, BodySetLink);
        if (grown && seed_range((uint) seed->value + 0x51F15EEDu, 0, 2)) {
            continue;
        }
        // what anyone may wear, not a kind's own (a robe)
        entity_array_d* shirts = zox_children_collect(world, realm, zox_id(Shirt));
        entity_array_d* pants = zox_children_collect(world, realm, zox_id(Shorts));
        const byte shirt_index = seed_range((uint) seed->value, 0, shirts->size);
        const byte shorts_index = seed_range((uint) seed->value + 0x9E3779B9u, 0, pants->size);
        const entity shirt = grown ? child_named(world, realm, zox_id(Shirt), shirt_index % 2 ? "striped vest" : "banded vest") :
            find_slot_type_index(world, shirts->data, shirts->size, zox_slot_shirt, shirt_index);
        const entity shorts = find_slot_type_index(world, pants->data, pants->size, zox_slot_shorts, shorts_index);
        byte body_updated = equip_item(world, e, chest_slot, zox_id(ShirtSlot), shirt);
        body_updated |= equip_item(world, e, chest_slot, zox_id(ShortsSlot), shorts);
        body_updated |= equip_worn_items(world, e, chest_slot);     // its kind's (WearLinks), over its clothes
        dispose_entity_array_d(shirts);
        dispose_entity_array_d(pants);
        if (body_updated) {
            dirty->value = zox_generate_body_start;
        }
    }
    zox_sys_on_end();
} zoxd_system(character_npc_equips_system);
