#define zoxel_shirt_variants 5
#define zoxel_shorts_variants 3
#define zoxel_cane_length 30    // in the gear's blueprint voxels, its hand to the ground
#define zoxel_trousers_leg 24   // trousers', to the shoes
#define zoxel_skirt_leg 12      // a robe's skirt's, how far below the hips: to about the knees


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
    // clone model
    entity model = zox_ins(world, model_base);
    zox_set_parent(world, model, realm);
    // Spawn Texture
    short length = octree_size(model_depth);
    entity texture = spawn_texture_from_vox(
        world,
        vox,
        byte2_single(length),
        direction_front);
    zox_set_unique_name(texture, vox_name);
    zox_set_parent(world, texture, realm);
    // Spawn Item
    entity e2 = spawn_realm_item_equip(
        world,
        realm,
        model,
        texture,
        name,
        slot);
    zox_setv(e2, MaxRenderDepth, model_depth);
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

// a garment's colours: its cloth, its trim (hems, belts), and what else shows (a waistcoat's shirt, a coat's buttons)
typedef struct {
    color cloth, trim, accent;
} garment_colors;

static inline garment_colors realm_cloth_colors(ecs* world, entity realm, lint seed, byte marks) {
    garment_colors colors = { .accent = color_white };
    if (marks & cloth_draped) {
        realm_undyed_colors(world, realm, seed, &colors.cloth, &colors.trim);
    } else {
        realm_gear_colors(zox_getv(realm, Seed), seed, &colors.cloth, &colors.trim);
    }
    return colors;
}

// cubey gear, from blueprints at the chest's depth (body_parts.c), so its voxels line up with the body's
static inline entity2 spawn_realm_gear(ecs* world, entity realm, lint seed, const char* name, byte slot_type, entity blueprint) {
    return spawn_realm_item_equip_blueprint(world, realm, seed, body_parts_depth(), name, slot_type, blueprint, 0, NULL);
}

// a garment's models, one a build, for the same one in other colours to take their shape: made by the first, its count set
#define garment_models_max 5
typedef struct {
    entity value[garment_models_max];
    byte count;
} garment_models;

#define sleeve_short 1      // round the top of the arm
#define sleeve_long 2       // down to the wrist

// a garment over the chest from a blueprint, in a slot (a shirt's, a coat's over it): margin its looseness, sleeve one of
//  sleeve_short.. (0 none), marks what's drawn on it (cloth_buttons..), tails a coat's (wide, long, deep; 0 none)
//  - models (NULL its own alone): the first garment's kept there, the next in its shape (garment_models)
static entity spawn_realm_chest_cloth(ecs* world, entity realm, const char* name, byte slot_type, lint seed,
    garment_colors colors, byte margin, byte sleeve, byte ripped, byte marks, byte3 tails, const float3* builds, byte builds_count, garment_models* models)
{
    garment_models own = { 0 };
    models = models ? models : &own;
    const byte shaped = models->count;
    const color all[] = { colors.cloth, colors.trim, colors.accent };
    const entity recolour = shaped ? spawn_blueprint_recolour(world, all, 3) : 0;
    const byte3 chest_nsize = byte3_scale3f(byte3_single(octree_size(nodegraph_max_depth)), player_chest_scale);
    // the shoulders, where they sit on it (character_body_spawn_system): centred, then up and dug in
    const byte3 shoulder_size = body_part_voxels((float3) { 0.6f, 0.4f, 0.4f }, 1);
    const byte dig = body_to_gear_blueprint(body_shoulder_dig());
    // the upper arm hangs under the shoulder's tip: centred on it, its PartOffset out
    const byte3 bicep_size = body_part_voxels((float3) { 0.36f, 0.52f, 0.36f }, 1);
    const int arm_x = (shoulder_size.x - bicep_size.x) / 2 - body_to_gear_blueprint(1);
    const byte drop = sleeve == sleeve_long ? bicep_size.y + body_part_voxels(player_forearm_scale, 1).y - 1 : bicep_size.y / 3;
    // a blueprint a build, fitted to it alone (gear_builds_spawn): the body wears its build's
    entity blueprints[builds_count];
    for (byte b = 0; b < builds_count; b++) {
        if (shaped) {
            blueprints[b] = recolour;
            continue;
        }
        chest_blob blobs[chest_blobs_count];
        get_chest_blobs(chest_nsize, builds[b], blobs);
        const byte chest_width = 2 * blobs[2].radius.x + 1;
        const byte chest_height = blobs[1].center.y + blobs[1].radius.y + 1;
        const byte shoulder_y = body_to_gear_blueprint(body_shoulder_offset_y()) + (chest_height - shoulder_size.y) / 2;
        // out past the chest to the shoulder's tip (capped, the shirt fits in its blueprint)
        const byte max_reach = (octree_size(nodegraph_max_depth) - chest_width - 2 * margin) / 2;
        const byte reach = !sleeve ? 0 : shoulder_size.x - dig < max_reach ? shoulder_size.x - dig : max_reach;
        blueprints[b] = spawn_blueprint_shirt(world, chest_nsize, shoulder_size, shoulder_y, nodegraph_max_depth,
            colors.cloth, colors.trim, colors.accent, margin, tails, reach, arm_x > 0 ? arm_x : 0, bicep_size.x, drop, ripped, marks,
            &builds[b], 1);
    }
    const entity2 item = spawn_realm_item_equip_blueprint(world, realm, seed, body_parts_depth(), name, slot_type, blueprints[0],
        models->value[0], shaped ? NULL : &models->value[0]);
    gear_builds_spawn(world, item.y, realm, blueprints, body_parts_depth(), seed, builds, builds_count, models->value, shaped);
    models->count = builds_count;
    if (tails.y) {
        zox_setv(item.x, ItemOffset, ((int3) { 0, -tails.y, 0 }));
    }
    return item.x;
}

// a realm shirt, for any build
entity spawn_realm_shirt_rips(ecs* world, entity realm, const char* name, lint seed_shift, byte margin, byte sleeve, byte ripped, byte marks) {
    const lint seed = zox_getv(realm, Seed) * seed_shift;
    const entity shirt = spawn_realm_chest_cloth(world, realm, name, zox_slot_shirt, seed, realm_cloth_colors(world, realm, seed, marks),
        margin, sleeve, ripped, marks, byte3_zero, zoxel_body_builds, zoxel_body_builds_count, NULL);
    if (!(marks & cloth_draped)) {      // a robe is its kind's alone (WearLinks), not for anyone to wear
        zox_add(shirt, Shirt);
    }
    if (ripped) {
        zox_add(shirt, RippedCloth);
    }
    return shirt;
}

entity spawn_realm_shirt(ecs* world, entity realm, const char* name, lint seed_shift, byte margin, byte sleeve, byte marks) {
    return spawn_realm_shirt_rips(world, realm, name, seed_shift, margin, sleeve, 0, marks);
}

// legwear over the hips, a leg down over each thigh (the shorts slot's PartOffset is zox_shorts_leg's, longer ones moved
//  down by the rest)
static entity spawn_realm_leg_cloth(ecs* world, entity realm, const char* name, lint seed, garment_colors colors, byte margin,
    byte leg, byte marks, garment_models* models)
{
    const byte3 hips_size = body_part_voxels((float3) { 0.92f, 0.4f, 0.6f }, 1);
    const byte3 thigh_size = body_part_voxels((float3) { 0.42f, 0.76f, 0.42f }, 1);
    // the thighs' corners in the hips (bottom anchor, their PartOffset), a leg's corner is its thigh's in the shorts
    const byte thigh_offset = body_to_gear_blueprint(octree_size(body_limb_depth()) / 4);
    const byte thigh_x = (hips_size.x - thigh_size.x) / 2;
    const byte2 legs_x = { thigh_x - thigh_offset, thigh_x + thigh_offset };
    const color all[] = { colors.cloth, colors.trim };
    const byte shaped = models && models->count;
    const entity blueprint = shaped ? spawn_blueprint_recolour(world, all, 2) : spawn_blueprint_shorts(world, hips_size, thigh_size, legs_x, nodegraph_max_depth,
        colors.cloth, colors.trim, margin, leg, marks);
    const entity e = spawn_realm_item_equip_blueprint(world, realm, seed, body_parts_depth(), name, zox_slot_shorts, blueprint,
        shaped ? models->value[0] : 0, models && !shaped ? &models->value[0] : NULL).x;
    if (models) {
        models->count = 1;
    }
    if (leg != zox_shorts_leg) {
        zox_setv(e, ItemOffset, ((int3) { 0, zox_shorts_leg - leg, 0 }));
    }
    return e;
}

// realm shorts, a skirt if draped (a robe's, its kind's alone)
entity spawn_realm_shorts(ecs* world, entity realm, const char* name, lint seed_shift, byte margin, byte marks) {
    const lint seed = zox_getv(realm, Seed) * seed_shift;
    const byte draped = (marks & cloth_draped) != 0;
    const entity shorts = spawn_realm_leg_cloth(world, realm, name, seed, realm_cloth_colors(world, realm, seed, marks), margin,
        draped ? zoxel_skirt_leg : zox_shorts_leg, marks, NULL);
    zox_add_id(shorts, draped ? zox_id(Skirt) : zox_id(Shorts));
    return shorts;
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
    zox_setv(helm, ItemOffset, ((int3) { 0, body_to_gear_blueprint(zoxel_hat_offset()) - helm_down, 0 }));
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
    zox_setv(hood, ItemOffset, ((int3) { 0, body_to_gear_blueprint(zoxel_hat_offset()) - down, -hood_back / 2 }));
    const color wood = color_rgb_to_color(hsv_to_color_rgb(realm_worn_wood_hsv(world, realm)));
    const entity cane = spawn_realm_gear(world, realm, seed + 1, "cane", zox_slot_held,
        spawn_blueprint_cane(world, zoxel_cane_length, nodegraph_max_depth, wood, ore_trim_color(wood))).x;
    zox_setv(cane, ItemOffset, ((int3) { 0, (cane_wide - zoxel_cane_length) / 2, 0 }));
    // one seed for both, so one cloth
    spawn_realm_shirt(world, realm, "robe", elder_robe_seed, 1, 1, cloth_draped);
    spawn_realm_shorts(world, realm, "robe skirt", elder_robe_seed, 1, cloth_draped);
    const byte3 foot = body_part_voxels(player_foot_scale, 1);
    spawn_realm_gear(world, realm, seed + 2, "sandals", zox_slot_shoes, spawn_blueprint_sandal(world, foot, nodegraph_max_depth,
        ore_trim_color(wood), wood, 1, foot.y));
}

// a merchant's suits (doc/design/shops.md), one a dye from the middling to the best, named by it: a tailed coat of the dye
//  over a waistcoat of the one under it, trousers a dark shade of the coat's; good shoes with any. Each shape's made once, the other dyes its voxels in their colours
#define suit_worst_dye 2
static const float3 suit_builds[] = { body_build_middle, { 0, 1, 0 } };     // well fed

static color shade_color(color c, float lightness, float chroma) {
    float3 lch = color_rgb_to_oklch(color_to_color_rgb(c));
    lch.x *= lightness;
    lch.y *= chroma;
    return color_rgb_to_color(oklch_to_color_rgb(lch));
}

static void spawn_realm_suits(ecs* world, entity realm, lint seed) {
    const byte builds = sizeof(suit_builds) / sizeof(float3);
    const color linen = realm_color(world, realm, (theme_pick) theme_pick_linen);
    const color gold = realm_color(world, realm, (theme_pick) theme_pick_gold);
    const color leather = realm_color(world, realm, (theme_pick) theme_pick_leather);
    char name[64];
    garment_models coats = { 0 }, waistcoats = { 0 }, trousers = { 0 };
    for (byte tier = suit_worst_dye; tier < 5; tier++) {
        const entity dye = find_dye(world, realm, tier), under_dye = find_dye(world, realm, tier - 1);
        if (!dye || !under_dye) {
            continue;
        }
        const color coat = zox_getv(dye, Color), under = zox_getv(under_dye, Color);
        ore_thing_name(world, dye, "coat", name, sizeof(name));
        const entity tailed = spawn_realm_chest_cloth(world, realm, name, zox_slot_armour, seed + tier, (garment_colors) { coat, shade_color(coat, 0.6f, 0.8f), gold },
            0, sleeve_long, 0, 0, (byte3) { 13, 11, 12 }, suit_builds, builds, &coats);
        ore_thing_name(world, dye, "waistcoat", name, sizeof(name));
        const entity waistcoat = spawn_realm_chest_cloth(world, realm, name, zox_slot_shirt, seed + 8 + tier, (garment_colors) { under, shade_color(coat, 0.8f, 1), linen },
            0, 0, 0, cloth_buttons | cloth_vee, byte3_zero, suit_builds, builds, &waistcoats);
        ore_thing_name(world, dye, "trousers", name, sizeof(name));
        const color cloth = shade_color(coat, 0.6f, 0.4f);
        const entity worn = spawn_realm_leg_cloth(world, realm, name, seed + 16 + tier, (garment_colors) { cloth, shade_color(cloth, 0.8f, 1), linen }, 1, zoxel_trousers_leg, cloth_round, &trousers);
        thing_made_of(world, tailed, dye);
        thing_made_of(world, waistcoat, under_dye);
        thing_made_of(world, worn, dye);
    }
    const byte3 foot = body_part_voxels(player_foot_scale, 1);
    spawn_realm_gear(world, realm, seed + 24, "good shoes", zox_slot_shoes, spawn_blueprint_shoe(world, realm, foot, nodegraph_max_depth,
        shade_color(leather, 1, 0.5f), gold, 1, foot.y + 1));
}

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

// a realm's clothes, cubey gear generated from blueprints like body parts (doc/features/body_equips.md): the first of each is
//  worn by players, renamed ones keep the name they're saved by
void spawn_realm_clothes(ecs* world, entity e) {
    spawn_realm_shirt(world, e, "shirt", 4441, 0, 1, cloth_buttons);    // with sleeves over the shoulders
    zox_set_persistent_name(world, spawn_realm_shirt(world, e, "striped vest", 5557, 0, 0, cloth_stripes),
        "vest");    // sleeveless, the player's spare shirt
    zox_set_persistent_name(world, spawn_realm_shirt(world, e, "pocket shirt", 6991, 1, 1,
        cloth_buttons | cloth_pocket), "loose shirt");
    zox_set_persistent_name(world, spawn_realm_shirt(world, e, "banded vest", 7919, 1, 0,
        cloth_stripes | cloth_pocket), "loose vest");
    spawn_realm_shirt_rips(world, e, "ripped shirt", 8501, 0, 1, 1, cloth_buttons);
    spawn_realm_shorts(world, e, "shorts", 6673, 0, cloth_drawstring);
    zox_set_persistent_name(world, spawn_realm_shorts(world, e, "side stripe shorts", 8887, 1, cloth_stripes),
        "loose shorts");
    spawn_realm_shorts(world, e, "town shorts", 9973, 0, cloth_seam | cloth_pocket);
    spawn_realm_shoes(world, e, "shoes", 7789, 1);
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
static inline void zoxel_town_outfit(lint seed, byte* shirt, byte* shorts) {
    *shirt = seed_range((uint) seed, 0, zoxel_shirt_variants);
    *shorts = seed_range((uint) seed + 0x9E3779B9u, 0, zoxel_shorts_variants);
}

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
        // what anyone may wear, not a kind's own (a robe)
        entity_array_d* shirts = zox_children_collect(world, realm, zox_id(Shirt));
        entity_array_d* pants = zox_children_collect(world, realm, zox_id(Shorts));
        byte shirt_index, shorts_index;
        zoxel_town_outfit(seed->value, &shirt_index, &shorts_index);
        const entity shirt = find_slot_type_index(world, shirts->data, shirts->size, zox_slot_shirt, shirt_index);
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
