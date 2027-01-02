// the player's chest's blueprint scale, flatter front to back than across, its shirt is fitted to its blobs
//  (spawn_realm_shirt, src/characters/sys/equipment.c)
const float3 player_chest_scale = { 0.5f, 0.54f, 0.44f };
// a foot's blueprint scale, flat, a shoe covers it (spawn_realm_shoes)
const float3 player_foot_scale = { 0.3f, 0.3f, 0.86f };
// a finger segment's blueprint scale: 3 down a finger, 4 fingers across a hand's palm (parts/sys/combine.c)
const float3 player_finger_scale = { 0.08f, 0.1f, 0.08f };
// the head's, limbs' and hands' blueprint scales, gear is fitted to them (spawn_realm_plate_set)
const float3 player_head_scale = { 0.82f, 0.82f, 0.82f };
const float3 player_shoulder_scale = { 0.4f, 0.4f, 0.4f };
const float3 player_calf_scale = { 0.34f, 0.86f, 0.34f };
const float3 player_hand_scale = { 0.32f, 0.3f, 0.14f };
const float3 player_thigh_scale = { 0.42f, 0.76f, 0.42f };
const float3 player_bicep_scale = { 0.36f, 0.56f, 0.36f };   // arms reach as a person's do, for the body (XR hands)
const float3 player_forearm_scale = { 0.36f, 0.66f, 0.36f };

// a realm's skin (hue, saturation, value), from its seed: its gear's colours are picked against it
//  (realm_gear_colors, equipment.c)
static inline float3 realm_skin_hsv(lint realm_seed) {
    return seed_to_hsv(666 * realm_seed, (float2) { 0, 360 }, (float2) { 22, 66 }, (float2) { 22, 66 });
}

// a gear slot definition on a part (doc/design/parts.md): what it holds (its SlotType), where (anchor, offset), its
//  kind's tag (HatSlot); a part's gear slots spawn with it (part_slot_spawn_gear)
static entity zoxel_gear_slot(ecs* world, entity part, byte type, byte anchor, int3 offset, entity tag) {
    const entity e = spawn_part_slot_definition(world, part, 0, type, anchor, offset, 1, part_side_any);
    zox_add_id(e, tag);
    return e;
}

// a hand's held slot (doc/design/parts.md Held): on the back what it holds hangs blade down, its grip between the shoulders
//  (the chest's top)
static void zoxel_held_slot(ecs* world, entity hand) {
    const int3 up = { 0, (int) (body_blueprint_length() * player_chest_scale.y) / 2, 0 };
    const entity e = zoxel_gear_slot(world, hand, zox_slot_held, body_anchor_back, up, zox_id(HeldSlot));
    zox_add(e, SlotOnBack);
    zox_add(e, SlotFlipped);
}

// how far a hat sits down over the head's top, in blueprint voxels
static inline byte zoxel_hat_offset() {
    return body_blueprint_length() / 5;
}

static void zoxel_body_part_definition(ecs* world, entity item, byte slot_type) {
    const byte shoulder_y = body_shoulder_offset_y();
    const byte shoulder_dig = body_shoulder_dig;
    const byte thigh_offset = body_blueprint_length() / 4;
    const byte hat_offset = zoxel_hat_offset();
    const entity head = 0, hips = 0, thigh = 0, calf = 0, foot = 0, shoulder = 0, bicep = 0, forearm = 0, hand = 0;
    switch (slot_type) {
            case zox_slot_core:
                part_item_attachment(world, item, body_anchor_core, int3_zero);
                zoxel_gear_slot(world, item, zox_slot_shirt, body_anchor_over, int3_zero, zox_id(ShirtSlot));
                zoxel_gear_slot(world, item, zox_slot_armour, body_anchor_over, int3_zero, zox_id(ArmourSlot));
                zoxel_gear_slot(world, item, zox_slot_back, body_anchor_back, int3_zero, zox_id(BackSlot));
                spawn_part_slot_definition(world, item, head, zox_slot_head, body_anchor_top, int3_zero, 0, part_side_any);
                spawn_part_slot_definition(world, item, hips, zox_slot_hips, body_anchor_bottom, (int3) { 0, 2, 0 }, 0, part_side_any);
                spawn_part_slot_definition(world, item, shoulder, zox_slot_lshoulder, body_anchor_left,
                    (int3) { shoulder_dig, shoulder_y, 0 }, 0, part_side_left);
                spawn_part_slot_definition(world, item, shoulder, zox_slot_rshoulder, body_anchor_right,
                    (int3) { -shoulder_dig, shoulder_y, 0 }, 0, part_side_right);
                break;
            case zox_slot_head:
                part_item_attachment(world, item, body_anchor_top, int3_zero);
                zoxel_gear_slot(world, item, zox_slot_hat, body_anchor_top, (int3) { 0, -hat_offset, 0 }, zox_id(HatSlot));
                zoxel_gear_slot(world, item, zox_slot_face, body_anchor_forward, int3_zero, zox_id(FaceSlot));
                break;
            case zox_slot_hips:
                part_item_attachment(world, item, body_anchor_bottom, (int3) { 0, 2, 0 });
                zoxel_gear_slot(world, item, zox_slot_shorts, body_anchor_over,
                    (int3) { 0, -zox_shorts_leg, 0 }, zox_id(ShortsSlot));
                spawn_part_slot_definition(world, item, thigh, zox_slot_lthigh, body_anchor_bottom,
                    (int3) { thigh_offset, 1, 0 }, 0, part_side_left);
                spawn_part_slot_definition(world, item, thigh, zox_slot_rthigh, body_anchor_bottom,
                    (int3) { -thigh_offset, 1, 0 }, 0, part_side_right);
                break;
            case zox_slot_lthigh:
                part_item_attachment(world, item, body_anchor_bottom, (int3) { thigh_offset, 1, 0 });
                zoxel_gear_slot(world, item, zox_slot_thigh_guard, body_anchor_over, int3_zero, zox_id(ThighGuardSlot));
                spawn_part_slot_definition(world, item, calf, zox_slot_lcalf, body_anchor_bottom, (int3) { 1, 0, 1 }, 0,
                    part_side_left);
                spawn_part_slot_definition(world, item, calf, zox_slot_rcalf, body_anchor_bottom, (int3) { 1, 0, 1 }, 0,
                    part_side_right);
                break;
            case zox_slot_lcalf:
                part_item_attachment(world, item, body_anchor_bottom, (int3) { 1, 0, 1 });
                zoxel_gear_slot(world, item, zox_slot_leg_guard, body_anchor_over, int3_zero, zox_id(LegGuardSlot));
                spawn_part_slot_definition(world, item, foot, zox_slot_lfoot, body_anchor_bottom, (int3) { 0, 1, 4 }, 0,
                    part_side_left);
                spawn_part_slot_definition(world, item, foot, zox_slot_rfoot, body_anchor_bottom, (int3) { 0, 1, 4 }, 0,
                    part_side_right);
                break;
            case zox_slot_lfoot:
                part_item_attachment(world, item, body_anchor_bottom, (int3) { 0, 1, 4 });
                zoxel_gear_slot(world, item, zox_slot_shoes, body_anchor_over, int3_zero, zox_id(ShoeSlot));
                break;
            case zox_slot_lshoulder:
                part_item_attachment(world, item, body_anchor_left, (int3) { shoulder_dig, shoulder_y, 0 });
                zoxel_gear_slot(world, item, zox_slot_shoulder_guard, body_anchor_over, int3_zero,
                    zox_id(ShoulderGuardSlot));
                spawn_part_slot_definition(world, item, bicep, zox_slot_lbicep, body_anchor_bottom, (int3) { -1, 1, 0 }, 0,
                    part_side_left);
                spawn_part_slot_definition(world, item, bicep, zox_slot_rbicep, body_anchor_bottom, (int3) { 1, 1, 0 }, 0,
                    part_side_right);
                break;
            case zox_slot_lbicep:
                part_item_attachment(world, item, body_anchor_bottom, (int3) { -1, 1, 0 });
                zoxel_gear_slot(world, item, zox_slot_arm_guard, body_anchor_over, int3_zero, zox_id(ArmGuardSlot));
                spawn_part_slot_definition(world, item, forearm, zox_slot_lforearm, body_anchor_bottom, int3_zero, 0,
                    part_side_left);
                spawn_part_slot_definition(world, item, forearm, zox_slot_rforearm, body_anchor_bottom, int3_zero, 0,
                    part_side_right);
                break;
            case zox_slot_lforearm:
                part_item_attachment(world, item, body_anchor_bottom, int3_zero);
                zoxel_gear_slot(world, item, zox_slot_bracer, body_anchor_over, int3_zero, zox_id(BracerSlot));
                spawn_part_slot_definition(world, item, hand, zox_slot_lhand, body_anchor_bottom, (int3) { 0, 1, 1 }, 0,
                    part_side_left);
                spawn_part_slot_definition(world, item, hand, zox_slot_rhand, body_anchor_bottom, (int3) { 0, 1, 1 }, 0,
                    part_side_right);
                break;
            case zox_slot_lhand:
                part_item_attachment(world, item, body_anchor_bottom, (int3) { 0, 1, 1 });
                zoxel_gear_slot(world, item, zox_slot_gloves, body_anchor_over, int3_zero, zox_id(GloveSlot));
                zoxel_held_slot(world, item);
                break;
            default:
                break;
        }
}

// the builds a realm's parts are made in, muscle, fat and hunch (parts' fun/build.c): a body's parts the nearest its own, the
//  first its items' own (their icons, a body with none)
//  - average, then lean, muscular, fat and both: a body type each; then hunched, lean
static const float3 zoxel_body_builds[] = { body_build_middle, { 0, 0, 0 }, { 1, 0, 0 }, { 0, 1, 0 }, { 1, 1, 0 }, { 0.25f, 0.3f, 1 } };
#define zoxel_body_builds_count (sizeof(zoxel_body_builds) / sizeof(float3))
#define zoxel_limb_builds_count (zoxel_body_builds_count - 1)   // less the hunched one, only a chest's (and its shirts')
#define zoxel_body_build zoxel_body_builds[0]

// how much muscle (x) and fat (y) show on each part: a thigh and upper arm carry fat, a shoulder and calf muscle
#define zoxel_build_weight_chest ((float2) { 1, 1 })
#define zoxel_build_weight_hips ((float2) { 0.4f, 1 })
#define zoxel_build_weight_thigh ((float2) { 1, 1 })
#define zoxel_build_weight_calf ((float2) { 1, 0.6f })
#define zoxel_build_weight_shoulder ((float2) { 1, 0.4f })
#define zoxel_build_weight_bicep ((float2) { 1, 1 })

static entity2 spawn_zoxel_body_part(ecs* world, entity realm, lint seed, byte model_depth, const char* name, byte slot_type,
    entity blueprint, float3 blueprint_scale, byte dbg_log)
{
    const entity2 item = spawn_realm_body_part2(world, realm, seed, model_depth, name, slot_type, blueprint, blueprint_scale,
        dbg_log);
    zoxel_body_part_definition(world, item.x, slot_type);
    return item;
}

// people whose whole body, hair on it, is one graph (res/graphs/people/<name>_haired.graph), cut into its parts: a name is all one takes, its kind by it too (spawn_people_kinds)
static const char* const zoxel_people[] = { "eve", "adam" };

static void spawn_people_bodies(ecs* world, entity realm, lint seed) {
    for (byte i = 0; i < sizeof(zoxel_people) / sizeof(*zoxel_people); i++) {
        char path[64];
        snprintf(path, sizeof(path), "people/%s_haired.graph", zoxel_people[i]);
        const entity graph = find_graph_file(world, path);
        if (graph) {
            spawn_body_set(world, realm, zoxel_people[i], graph, seed_of(seed, zoxel_people[i], 0));
        } else {
            zox_loge("[people] no graph [%s]", path);
        }
    }
}

// where a grown body's clothes go: they're made round whoever wears them, so it needs no more
static void people_clothes_slots(ecs* world, entity set) {
    entity_array_d* items = zox_children_collect(world, set, zox_id(Item));
    const entity chest = find_slot_type(world, items->data, items->size, zox_slot_core), hips = find_slot_type(world, items->data, items->size, zox_slot_hips);
    dispose_entity_array_d(items);
    zoxel_gear_slot(world, chest, zox_slot_shirt, body_anchor_over, int3_zero, zox_id(ShirtSlot));
    zoxel_gear_slot(world, hips, zox_slot_shorts, body_anchor_over, int3_zero, zox_id(ShortsSlot));
}

// NOTE: Confusing AF atm, nodegraphs use a set size, 32 atm, however the vox models spawn at any size, and fill gets scaled to those
//      - so we have two sizes created per model
// color skin_color = (color) { 200, 155, 133, 255 };
// color eye_color = (color) { 55, 200, 99, 255 };
void bodys_realm_spawn_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    zox_sys_in(Seed);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        zox_sys_i(Seed, seed);
        generate_step_end(world, e, zox_id(GenerateBodies), counter);
        lint spawn_count = 0;
        // byte variants = 1;
        byte max_part_depth = body_whole_depth();
        byte blueprint_depth = nodegraph_max_depth;
        short blueprint_length = octree_size(blueprint_depth);
        if (max_part_depth > model_lods_max_length) {     // (its deepest model is one less)
            zox_logw("[bodys_realm_spawn_system] Does not support depth [%i] max is [%i]",
                max_part_depth,
                model_lods_max_length);
            continue;
        }
        lint body_seed = 666 * seed->value;
        color_rgb skin_color_rgb = hsv_to_color_rgb(realm_skin_hsv(seed->value));
        float3 skin_hsv = color_rgb_to_hsv(skin_color_rgb);
        color skin_color = color_rgb_to_color(skin_color_rgb);
        float3 eye_hsv = (float3) {
            ((int)skin_hsv.x + 180) % 360, // frand_range(0, 360),
            frand_range(44, 64),
            seed_range(body_seed * 222, 50, 88)
        };
        color eye_color = hsv_to_color(eye_hsv);
        const color bone_color = realm_color(world, e, (theme_pick) theme_pick_bone);    // inside: seen once its flesh is gone
        // Chest
        {
            // flatter front to back than across, like a person (the shirt fits it, player_chest_scale)
            float3 blueprint_scale = player_chest_scale;
            // Our Chest Blueprint involving Shapes + other nodes
            byte3 blueprint_size = byte3_scale3f(byte3_single(blueprint_length), blueprint_scale);
            const part_shape shape = { blueprint_size, 1, zoxel_build_weight_chest };
            entity blueprint = spawn_blueprint_chest(world, e, shape, blueprint_depth, skin_color, bone_color, zoxel_body_build);
            lint seed = 888 * (body_seed + spawn_count++);
            byte model_depth = max_part_depth - 1 < 0 ? 0 : max_part_depth - 1;
            const entity2 part = spawn_zoxel_body_part(world, e, seed, model_depth, "chest", zox_slot_core, blueprint,
                blueprint_scale, dbg_log);
            part_builds_spawn(world, part, blueprint, model_depth, seed, zoxel_body_builds, zoxel_body_builds_count,
                shape, chest_lobes);
        }
        // Head
        {
            float3 blueprint_scale = player_head_scale;    // a humanoid fits 2 blocks tall, its hat too (tst body_views)
            lint seed = 16663 * (body_seed + spawn_count++);
            byte model_depth = max_part_depth - 2 < 0 ? 0 : max_part_depth - 2;
            // Spawn Blueprint
            byte3 blueprint_size = byte3_scale3f(byte3_single(blueprint_length), blueprint_scale);
            entity blueprint = spawn_blueprint_head_in_realm(
                world,
                e,
                blueprint_size,
                blueprint_depth,
                skin_color,
                eye_color,
                bone_color);
            entity2 e2 = spawn_zoxel_body_part(
                world,
                e,
                seed,
                model_depth,
                "head",
                zox_slot_head,
                blueprint,
                blueprint_scale,
                dbg_log);
            zox_add(e2.x, Head);
        }
        // Hips
        {
            float3 blueprint_scale = (float3) { 0.92f, 0.4f, 0.6f };
            lint seed = 3363 * (body_seed + spawn_count++);
            byte model_depth = max_part_depth - 2 < 0 ? 0 : max_part_depth - 2;
            // Spawn Blueprint
            byte3 blueprint_size = byte3_scale3f(byte3_single(blueprint_length), blueprint_scale);
            const part_shape shape = { blueprint_size, 1, zoxel_build_weight_hips };
            entity blueprint = spawn_blueprint_hips(world, shape, blueprint_depth, skin_color, bone_color, zoxel_body_build);
            const entity2 part = spawn_zoxel_body_part(world, e, seed, model_depth, "hips", zox_slot_hips, blueprint,
                blueprint_scale, dbg_log);
            part_builds_spawn(world, part, blueprint, model_depth, seed, zoxel_body_builds, zoxel_limb_builds_count,
                shape, hips_lobes);
        }
        // Thigh
        {
            float3 blueprint_scale = player_thigh_scale;
            lint seed = 3363 * (body_seed + spawn_count++);
            byte model_depth = max_part_depth - 2 < 0 ? 0 : max_part_depth - 2;
            // Spawn Blueprint
            byte3 blueprint_size = byte3_scale3f(byte3_single(blueprint_length), blueprint_scale);
            // its bottom (the knee) 70% of its top's width
            const part_shape shape = { blueprint_size, 0.7f, zoxel_build_weight_thigh };
            entity blueprint = spawn_blueprint_limb(world, e, shape, blueprint_depth, skin_color, bone_color,
                (uint) body_seed + spawn_count * 7919u, zoxel_body_build);
            const entity2 part = spawn_zoxel_body_part(world, e, seed, model_depth, "thigh", zox_slot_lthigh, blueprint,
                blueprint_scale, dbg_log);
            part_builds_spawn(world, part, blueprint, model_depth, seed, zoxel_body_builds, zoxel_limb_builds_count,
                shape, limb_lobes);
        }
        // Calf
        {
            float3 blueprint_scale = player_calf_scale;
            lint seed = 3363 * (body_seed + spawn_count++);
            byte model_depth = max_part_depth - 2 < 0 ? 0 : max_part_depth - 2;
            // Spawn Blueprint
            byte3 blueprint_size = byte3_scale3f(byte3_single(blueprint_length), blueprint_scale);
            const part_shape shape = { blueprint_size, 0.6f, zoxel_build_weight_calf }; // into a narrow ankle
            entity blueprint = spawn_blueprint_limb(world, e, shape, blueprint_depth, skin_color, bone_color,
                (uint) body_seed + spawn_count * 7919u, zoxel_body_build);
            const entity2 part = spawn_zoxel_body_part(world, e, seed, model_depth, "calf", zox_slot_lcalf, blueprint,
                blueprint_scale, dbg_log);
            part_builds_spawn(world, part, blueprint, model_depth, seed, zoxel_body_builds, zoxel_limb_builds_count,
                shape, limb_lobes);
        }
        // Feet
        {
            float3 blueprint_scale = player_foot_scale;
            lint seed = 3363 * (body_seed + spawn_count++);
            byte model_depth = max_part_depth - 2 < 0 ? 0 : max_part_depth - 2;
            // Spawn Blueprint
            byte3 blueprint_size = byte3_scale3f(byte3_single(blueprint_length), blueprint_scale);
            entity blueprint = spawn_blueprint_foot(
                world,
                e,
                blueprint_size,
                blueprint_depth,
                skin_color, bone_color, (uint) body_seed + spawn_count * 7919u);
            spawn_zoxel_body_part(
                world,
                e,
                seed,
                model_depth,
                "foot",
                zox_slot_lfoot,
                blueprint,
                blueprint_scale,
                dbg_log);
        }
        // Shoulder
        {
            float3 blueprint_scale = player_shoulder_scale;  // narrow, the body fits a doorway (tst doorway)
            lint seed = 3363 * (body_seed + spawn_count++);
            byte model_depth = max_part_depth - 2 < 0 ? 0 : max_part_depth - 2;
            // Spawn Blueprint
            byte3 blueprint_size = byte3_scale3f(byte3_single(blueprint_length), blueprint_scale);
            const part_shape shape = { blueprint_size, 0.7f, zoxel_build_weight_shoulder };  // into the elbow
            entity blueprint = spawn_blueprint_limb(world, e, shape, blueprint_depth, skin_color, bone_color,
                (uint) body_seed + spawn_count * 7919u, zoxel_body_build);
            const entity2 part = spawn_zoxel_body_part(world, e, seed, model_depth, "shoulder", zox_slot_lshoulder,
                blueprint, blueprint_scale, dbg_log);
            part_builds_spawn(world, part, blueprint, model_depth, seed, zoxel_body_builds, zoxel_limb_builds_count,
                shape, limb_lobes);
        }
        // Bicep
        {
            float3 blueprint_scale = player_bicep_scale;
            lint seed = 3363 * (body_seed + spawn_count++);
            byte model_depth = max_part_depth - 2 < 0 ? 0 : max_part_depth - 2;
            // Spawn Blueprint
            byte3 blueprint_size = byte3_scale3f(byte3_single(blueprint_length), blueprint_scale);
            const part_shape shape = { blueprint_size, 0.66f, zoxel_build_weight_bicep }; // into the wrist
            entity blueprint = spawn_blueprint_limb(world, e, shape, blueprint_depth, skin_color, bone_color,
                (uint) body_seed + spawn_count * 7919u, zoxel_body_build);
            const entity2 part = spawn_zoxel_body_part(world, e, seed, model_depth, "bicep", zox_slot_lbicep, blueprint,
                blueprint_scale, dbg_log);
            part_builds_spawn(world, part, blueprint, model_depth, seed, zoxel_body_builds, zoxel_limb_builds_count,
                shape, limb_lobes);
        }
        // Forearms
        {
            float3 blueprint_scale = player_forearm_scale;
            lint seed = 3363 * (body_seed + spawn_count++);
            byte model_depth = max_part_depth - 2 < 0 ? 0 : max_part_depth - 2;
            // Spawn Blueprint
            byte3 blueprint_size = byte3_scale3f(byte3_single(blueprint_length), blueprint_scale);
            entity blueprint = spawn_blueprint_flesh_part(
                world,
                e,
                blueprint_size,
                blueprint_depth,
                skin_color, bone_color, (uint) body_seed + spawn_count * 7919u);
            spawn_zoxel_body_part(
                world,
                e,
                seed,
                model_depth,
                "forearm",
                zox_slot_lforearm,
                blueprint,
                blueprint_scale,
                dbg_log);
        }
        // Hands: a palm (a box, its fingers flush along its bottom) about as long as wide, thin as a hand, a finger
        //  segment's model under it (its fingers and thumb, parts/fun/hand.c)
        {
            float3 blueprint_scale = player_hand_scale;
            lint seed = 3363 * (body_seed + spawn_count++);
            byte model_depth = max_part_depth - 2 < 0 ? 0 : max_part_depth - 2;
            // Spawn Blueprint
            byte3 blueprint_size = byte3_scale3f(byte3_single(blueprint_length), blueprint_scale);
            entity blueprint = spawn_blueprint_flesh_box(world, blueprint_size, blueprint_depth, skin_color, bone_color, (uint) body_seed + spawn_count * 7919u);
            const entity2 hand = spawn_zoxel_body_part(world, e, seed, model_depth, "hand", zox_slot_lhand, blueprint,
                blueprint_scale, dbg_log);
            const byte3 finger_size = byte3_scale3f(byte3_single(blueprint_length), player_finger_scale);
            const entity finger = spawn_blueprint_finger(world, finger_size, blueprint_depth, skin_color, bone_color,
                (uint) body_seed + spawn_count * 7919u);
            spawn_realm_blueprint_item(world, hand.x, 1, model_depth, finger, "finger", seed + 1,
                model_icon_size(model_depth), zox_slot_lhand, 0, NULL);
        }
        float3 skin_hsv2 = (float3) {
            frand_range(0, 360),
            frand_range(5, 75),
            frand_range(5, 55)
        };
        color skin_color2 = hsv_to_color(skin_hsv2);
        float3 eye_hsv2 = (float3) {
            frand_range(0, 360),
            frand_range(44, 64),
            frand_range(40, 72)
        };
        color eye_color2 = hsv_to_color(eye_hsv2);
        // Chest2
        {
            float3 blueprint_scale = (float3) { 0.54f, 0.46f, 0.4f };
            // Our Chest Blueprint involving Shapes + other nodes
            byte3 blueprint_size = byte3_scale3f(byte3_single(blueprint_length), blueprint_scale);
            const part_shape shape = { blueprint_size, 1, zoxel_build_weight_chest };
            entity blueprint = spawn_blueprint_chest(world, e, shape, blueprint_depth, skin_color2, bone_color, zoxel_body_build);
            // Model Data
            lint seed = 888 * (body_seed + spawn_count++);
            byte model_depth = max_part_depth - 1 < 0 ? 0 : max_part_depth - 1;
            spawn_zoxel_body_part(
                world,
                e,
                seed,
                model_depth,
                "chest2",
                zox_slot_core,
                blueprint,
                blueprint_scale,
                dbg_log);
        }
        // Head_2
        {
            float3 blueprint_scale = float3_single(0.76f);
            lint seed = 16663 * (body_seed + spawn_count++);
            byte model_depth = max_part_depth - 2 < 0 ? 0 : max_part_depth - 2;
            // Spawn Blueprint
            byte3 blueprint_size = byte3_scale3f(byte3_single(blueprint_length), blueprint_scale);
            entity blueprint = spawn_blueprint_head_in_realm(
                world,
                e,
                blueprint_size,
                blueprint_depth,
                skin_color2,
                eye_color2,
                bone_color);
            entity2 e2 = spawn_zoxel_body_part(
                world,
                e,
                seed,
                model_depth,
                "head2",
                zox_slot_head,
                blueprint,
                blueprint_scale,
                dbg_log);
            zox_add(e2.x, Head);
        }
        spawn_people_bodies(world, e, seed->value);
        zox_logv("At [%f] Realm [bodys] [X] spawned.", zox_current_time);
    }
    zox_sys_on_end();
} zoxd_system(bodys_realm_spawn_system);

// a realm starts generating (core Generating): its body parts are work to do
void realm_bodies_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateBodies));
}
