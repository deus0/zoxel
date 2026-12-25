// tst: realm_models, zoxel's realm's generated models have the shapes they're meant to (their voxels, not the look)
//  - every model: something filled, in one piece (6 neighbour flood fill: a chest's belly apart from its ribs fails),
//    but those loose by what they are (flowers, rubble)
//  - body parts mirrored left to right (solid or not, colours may differ: eyes)
//  - Chest: no layer under 70% of the layers above and below it (the belly joined to the ribs)
//  - Head: a neck at the bottom, centred, narrower than the head, the widest above it; eyes showing on the face
//  - its head graphs fit its own cranium shape (parts/_.c)
//  - cookie: its chips stand out from the dough (hues apart, or far brighter or darker)
//  - clothes given a new name keep the one they're saved by (a player's inventory finds them by it)
//  - the game's: its realm's content (gam/zoxel/<module>/sys: body_parts.c's sizes and builds, food.c's colours from the realm's
//    theme), a realm of its own on the menus; the shape nodes themselves are models' model_shapes, on graphs of its own
//    (helpers in src/models/tst/shapes.c)
//  - run: bash bsh/tst.sh realm_models (models to look at: bash bsh/tools/model.sh <name>)
byte zox_tst_shapes_stage = 0;
int zox_tst_shapes_frames = 0;
entity zox_tst_shapes_realm = 0;
const char* zox_tst_shapes_needed[] = { "head", "chest", "cookie" };
#define zox_tst_shapes_needed_count 3
// mirrored left to right (the realm's body parts that are symmetric on their own, not a left or right limb's)
const char* zox_tst_shapes_mirrored[] = { "head", "chest", "hips", "head2", "chest2" };
#define zox_tst_shapes_mirrored_count 5
// in pieces by what they are: flowers' stalks, rubble, a block eaten full of holes
const char* zox_tst_shapes_loose[] = { "model_stalks", "model_debris", "model_decayed" };
#define zox_tst_shapes_loose_count 3

// renamed clothes: the name saved, the name shown
static const char* zox_tst_shapes_renamed[][2] = { { "vest", "striped vest" }, { "loose_shirt", "pocket shirt" },
    { "loose_vest", "banded vest" }, { "loose_shorts", "side stripe shorts" } };

byte zox_tst_realm_models_ready(ecs* world) {
    zox_tst_shapes_frames++;
    zox_tst_progress(zox_tst_shapes_stage * 10000 + zox_tst_shapes_frames);
    if (zox_tst_shapes_stage == 0) {
        zox_tst_waiting = "the game and app to spawn a realm into";
        if (!zox_valid(local_game) || !zox_valid(main_app)) {
            return 0;
        }
        zox_tst_shapes_realm = spawn_realm(world, local_game, 666);
        realm_generate_start(world, zox_tst_shapes_realm);
        zox_tst_shapes_stage = 1;
        zox_tst_shapes_frames = 0;
        return 0;
    }
    zox_tst_waiting = "the realm to generate its models (Head, Chest, cookie)";
    if (realm_generating(world, zox_tst_shapes_realm)) {
        return 0;
    }
    for (int i = 0; i < zox_tst_shapes_needed_count; i++) {
        if (!zox_tst_shapes_find(world, zox_tst_shapes_realm, zox_tst_shapes_needed[i])) {
            return 0;
        }
    }
    // the rest of the models a little longer
    return zox_tst_shapes_frames > 30;
}

void zox_tst_realm_models_check(ecs* world) {
    const entity realm = zox_tst_shapes_realm;
    int checked = 0;
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int j = 0; j < it.count; j++) {
            const entity child = it.entities[j];
            // vox files (unnamed, made by hand: a hat's feather can stand apart) aren't generated, skip them
            if (!zox_tst_model_views_mesh_of(world, child) || !zox_getn(child)) {
                continue;
            }
            const entity model = zox_has(child, ModelLink) ? zox_get_link(world, child, ModelLink) : child;
            const entity vox = get_model_vox(world, model);
            zox_tst_grid g = zox_tst_grid_read(world, vox);
            if (!g.voxels) {
                continue;
            }
            const char* name = zox_getn(child);
            byte loose = 0;
            for (int m = 0; m < zox_tst_shapes_loose_count; m++) {
                loose |= zox_tst_shapes_named(name, zox_tst_shapes_loose[m]);
            }
            if (loose) {
                free(g.voxels);
                continue;
            }
            byte mirrored = 0;
            for (int m = 0; m < zox_tst_shapes_mirrored_count; m++) {
                mirrored |= zox_tst_shapes_named(name, zox_tst_shapes_mirrored[m]);
            }
            zox_tst_shape_whole(&g, name, mirrored);
            if (zox_tst_shapes_named(name, "head")) {
                zox_tst_shape_head(&g, name);
            }
            if (zox_tst_shapes_named(name, "chest")) {
                int worst_y;
                const int worst = zox_tst_shape_pinch(&g, name, &worst_y);
                zox_tst_check(worst >= 70, "the chest pinches to [%i]%% at layer [%i]: its parts don't join", worst, worst_y);
            }
            if (zox_tst_shapes_named(name, "cookie")) {
                // its dough's two shades first, its chips' after
                const ColorRGBs* colors = zox_get(vox, ColorRGBs);
                zox_tst_check(colors->length >= 4, "the cookie has [%i] colours, not its two doughs and two chips", colors->length);
                if (colors->length >= 4) {
                    const float3 dough = color_rgb_to_hsv(colors->value[0]);
                    const float3 chip = color_rgb_to_hsv(colors->value[2]);
                    float hue_apart = fabsf(dough.x - chip.x);
                    hue_apart = hue_apart > 180 ? 360 - hue_apart : hue_apart;
                    const float value_apart = fabsf(dough.z - chip.z);
                    zox_log("[tst] cookie: dough hsv [%.0f %.0f %.0f] chips [%.0f %.0f %.0f], hues [%.0f] apart",
                        dough.x, dough.y, dough.z, chip.x, chip.y, chip.z, hue_apart);
                    zox_tst_check(hue_apart >= 120 || value_apart >= 30,
                        "the cookie's chips don't stand out: hues [%.0f] apart, values [%.0f]", hue_apart, value_apart);
                }
            }
            free(g.voxels);
            checked++;
        }
    }
    for (int i = 0; i < 4; i++) {
        const char* saved = zox_tst_shapes_renamed[i][0];
        const char* shown = zox_tst_shapes_renamed[i][1];
        const entity item = find_named_child(world, realm, zox_id(EquipItem), shown);
        const char* name = zox_get_name(item);
        zox_tst_check(item && name && !strcmp(name, saved), "the [%s] is saved as [%s], not [%s]", shown, name, saved);
    }
    zox_tst_check(checked >= zox_tst_shapes_needed_count, "only [%i] models checked", checked);
    zox_tst_realm_heads_check(world, realm);
}
