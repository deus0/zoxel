// tool: block_views, each block kind's vox (its node graph, models/ins/block_graphs.c) drawn by the game, to look at
//  - bash bsh/tool.sh view_blocks, then look at tst/debug/block_views/<kind>.png (and blocks.png, all of them)
//  - the kinds and their settings are tst block_vox_graphs' (zox_tst_block_vox_cases_data, zox_tst_block_vox_set), but
//    its ores: a realm's (seed 666) instead, each by its name, type (Ore) and rarity, its model's settings
//  - a kind a screenshot: a grid of 12 views on gray, a row a depth (4, 5, 6: 16, 32, 64 voxels a block), a column an
//    angle (from 4 corners, above), each view's model scaled to fit; its kind and depth on a label in each view's
//    bottom right, its depth top left (game ui, on the tool's empty canvas)
//  - zox_tst_block=<name> for one kind (i.e. dirt, or ore for the realm's ores)
//  - each kind from 3 seeds (zox_tst_variants=<n>): <kind>.png, <kind>_2.png, <kind>_3.png; grass as the game's
//  - each view a camera filtered to its own copy of its depth's mesh (CameraRenderer), as tst model_views
#define dbg_block_views_depths 3
#define dbg_block_views_angles 4
#define dbg_block_views_count (dbg_block_views_depths * dbg_block_views_angles)
const byte dbg_block_views_depth_values[dbg_block_views_depths] = { 4, 5, 6 };
const float3 dbg_block_views_spot = { 0, 0, 0 };   // its cameras draw only their copies (CameraFilter)
byte dbg_block_views_stage = 0;
int dbg_block_views_kind = -1;
byte dbg_block_views_variant = 0;   // a kind's seed: its case's, then others (zox_tst_variants, 3)
int dbg_block_views_frames = 0;
uint dbg_block_views_passes = 0;
entity dbg_block_views_cameras[dbg_block_views_count];
entity dbg_block_views_clones[dbg_block_views_count];
entity dbg_block_views_labels[dbg_block_views_count];
entity dbg_block_views_depth_labels[dbg_block_views_count];
entity dbg_block_views_models[dbg_block_views_depths];
#define dbg_block_views_ores_max 16
entity dbg_block_views_realm = 0;
entity dbg_block_views_ores[dbg_block_views_ores_max];
byte dbg_block_views_ores_count = 0;

// a kind: the fixed cases (but their ores), then the realm's ores
static byte dbg_block_views_is_ore(int kind) {
    return kind >= zox_tst_block_vox_cases;
}

// a realm ore's name, its ZoxName
static void dbg_block_views_ore_name(ecs* world, entity block, char* out, int size) {
    snprintf(out, size, "%s", zox_get(block, ZoxName)->value);
}

// a kind's label: its name (an ore's: its name and type)
static void dbg_block_views_label(ecs* world, int kind, char* out, int size) {
    if (!dbg_block_views_is_ore(kind)) {
        snprintf(out, size, dbg_block_views_variant ? "%s %i" : "%s", zox_tst_block_vox_cases_data[kind].name,
            dbg_block_views_variant + 1);
        return;
    }
    const entity block = dbg_block_views_ores[kind - zox_tst_block_vox_cases];
    char name[32];
    dbg_block_views_ore_name(world, block, name, sizeof(name));
    snprintf(out, size, "%s Ore", name);
}

// how many seeds a kind's shown with (zox_tst_variants, 3), a realm's ores one (their own)
static byte dbg_block_views_variants(int kind) {
    const char* count = getenv("zox_tst_variants");
    return dbg_block_views_is_ore(kind) ? 1 : count && count[0] ? int_max(1, atoi(count)) : 3;
}

// the next kind to look at after kind (zox_tst_block: only the one named, ore: the realm's ores), -1 past the last
static int dbg_block_views_next(ecs* world, int kind) {
    const char* wanted = getenv("zox_tst_block");
    const byte all = !wanted || !wanted[0];
    for (int i = kind + 1; i < zox_tst_block_vox_cases + dbg_block_views_ores_count; i++) {
        if (!dbg_block_views_is_ore(i)) {
            if (!zox_tst_block_vox_cases_data[i].rarity && (all || !strcmp(wanted, zox_tst_block_vox_cases_data[i].name))) {
                return i;
            }
            continue;
        }
        char name[32];
        dbg_block_views_ore_name(world, dbg_block_views_ores[i - zox_tst_block_vox_cases], name, sizeof(name));
        if (all || !strcmp(wanted, "ore") || !strcmp(wanted, name)) {
            return i;
        }
    }
    return -1;
}

// a depth a block: a multi block kind's cube deeper (as the game's: bed and door + 1, street lamp + 2), to 7 at most,
//  its rows' depths lower if they'd pass it (a street lamp's 3, 4, 5)
#define dbg_block_views_depth_max 7
static byte dbg_block_views_extra(int kind) {
    const byte depth = dbg_block_views_is_ore(kind) ? 0 : zox_tst_block_vox_cases_data[kind].depth;
    return depth > 5 ? depth - 5 : 0;
}

static byte dbg_block_views_vox_depth(int kind, byte d) {
    const byte last = dbg_block_views_depth_values[dbg_block_views_depths - 1] + dbg_block_views_extra(kind);
    const byte shift = last > dbg_block_views_depth_max ? last - dbg_block_views_depth_max : 0;
    return dbg_block_views_depth_values[d] + dbg_block_views_extra(kind) - shift;
}

// a kind's models, one a depth, its graph run on each (an ore's: its block's model's settings, the ore graph)
static void dbg_block_views_spawn_models(ecs* world, int kind) {
    for (byte d = 0; d < dbg_block_views_depths; d++) {
        const byte depth = dbg_block_views_vox_depth(kind, d);
        entity model;
        if (!dbg_block_views_is_ore(kind)) {
            const zox_tst_block_vox_case* c = &zox_tst_block_vox_cases_data[kind];
            model = spawn_vox_lods(world, 0, c->name, depth, NULL);
            zox_setv(model, Color, c->fill);
            zox_tst_block_vox_set(world, model, c, c->seed + dbg_block_views_variant * 7919);
            if (*c->graph == block_graph_rubble) {
                // grass as the game's (spawn_model_grass): its stalks its cube tall, on a sixth of its columns
                const int length = octree_size(depth);
                zox_setv(model, RubbleHeight, length - 1);
                zox_setv(model, RubbleCount, length * length / 6);
            }
        } else {
            const entity block = dbg_block_views_ores[kind - zox_tst_block_vox_cases];
            const entity source = zox_get_link(world, block, ModelLink);
            model = spawn_vox_lods(world, 0, "ore", depth, NULL);
            zox_setv(model, Color, zox_getv(source, Color));
            zox_setv(model, SecondaryColor, zox_getv(source, SecondaryColor));
            zox_setv(model, Seed, zox_getv(source, Seed));
            zox_setv(model, VRegions, zox_getv(source, VRegions));
            zox_setv(model, VoxColorRange, zox_getv(source, VoxColorRange));
            zox_add_id(model, rarity_tag(rarity_level(world, block)));
            set_block_vox_graph(world, model, block_graph_ore);
        }
        dbg_block_views_models[d] = model;
    }
}

// a depth's model's mesh, once generated and built, else 0
static entity dbg_block_views_mesh(ecs* world, byte d) {
    const entity model = dbg_block_views_models[d];
    if (!zox_valid(model) || zox_has(model, Generating)) {
        return 0;
    }
    const entity mesh = get_lodded_model(world, model, dbg_block_views_vox_depth(dbg_block_views_kind, d));
    return zox_valid(mesh) && !zox_has(mesh, BuildMesh) && mesh_index_count(world, mesh) ? mesh : 0;
}

// a label on a dark panel, over the views (layer 10)
static entity dbg_block_views_spawn_label(ecs* world, entity canvas, int2 at, const char* text, byte alignment) {
    return spawn_label(world, prefab_label2t, canvas, at, float2_zero, byte2_single(3 * ui_scale), text, 7 * ui_scale,
        alignment, 10, (color) { 24, 24, 28, 230 }, (color) { 70, 70, 80, 255 }, color_white, (color) { 0, 0, 0, 255 });
}

const float dbg_block_views_fov = 50;
const float3 dbg_block_views_directions[dbg_block_views_angles] = { { 1, 0.8f, 1 }, { -1, 0.8f, 1 }, { -1, 0.8f, -1 },
    { 1, 0.8f, -1 } };

// each view a copy of its depth's mesh centred on the spot, its camera far enough it fits, and its label
static void dbg_block_views_spawn_views(ecs* world, int kind) {
    const entity canvas = zox_get_link(world, zox_players[0], CanvasLink);
    const int2 screen = zox_getv(main_app, WindowSize);
    const int2 cell = { screen.x / dbg_block_views_angles, screen.y / dbg_block_views_depths };
    const int margin = 6 * ui_scale;
    for (int i = 0; i < dbg_block_views_count; i++) {
        const byte d = i / dbg_block_views_angles;
        const entity mesh = dbg_block_views_mesh(world, d);
        float3 centre;
        float radius;
        zox_tst_model_views_bounds(world, mesh, &centre, &radius);
        const entity clone = spawn_mesh3_clone(world, mesh);
        zox_add(clone, VoxMesh);
        zox_set_unique_name(clone, "block_views_model");
        zox_setv(clone, Position3D, float3_subtract(dbg_block_views_spot, centre));
        zox_setv(clone, Rotation3D, quaternion_identity);
        zox_setv(clone, Scale1, 1);
        const entity camera = dbg_block_views_cameras[i];
        const float distance = radius / sinf(dbg_block_views_fov * 0.5f * degreesToRadians) * 1.1f;
        const float3 position = float3_add(dbg_block_views_spot,
            float3_scale(float3_normalize(dbg_block_views_directions[i % dbg_block_views_angles]), distance));
        zox_setv(camera, Position3D, position);
        zox_setv(camera, Rotation3D, camera_look_at(position, dbg_block_views_spot));
        zox_setv(camera, CameraNearDistance, distance - radius * 1.2f);    // its depth's precision on the model
        zox_setv(camera, CameraFarDistance, distance + radius * 1.2f);
        zox_link(world, clone, CameraRenderer, camera);
        dbg_block_views_clones[i] = clone;
        // its bottom right, from the screen's bottom left (y up), its text right aligned, over the views (layer 10)
        //  its kind bottom right, its depth top left
        char name[48], depth[16];
        dbg_block_views_label(world, kind, name, sizeof(name));
        snprintf(depth, sizeof(depth), "depth %i", dbg_block_views_vox_depth(kind, d) - dbg_block_views_extra(kind));
        const int column = i % dbg_block_views_angles, row = dbg_block_views_depths - 1 - d;
        const int half = 7 * ui_scale;  // to a label's middle
        dbg_block_views_labels[i] = dbg_block_views_spawn_label(world, canvas,
            (int2) { (column + 1) * cell.x - margin, row * cell.y + margin + half }, name, zox_alignment_right);
        dbg_block_views_depth_labels[i] = dbg_block_views_spawn_label(world, canvas,
            (int2) { column * cell.x + margin, (row + 1) * cell.y - margin - half }, depth, zox_alignment_left);
    }
}

// a label's panel (its frame texture, a graph's, tst graph) made, its process done, and on the gpu
static byte dbg_block_views_panel_drawn(ecs* world, entity label) {
    return zox_get(label, TextureData)->length && zox_getv(label, Generate) == 0 && !zox_has(label, TextureDirty) &&
        !zox_valid(zox_get_link(world, label, NodeProcessLink)) &&
        zox_getv(label, TextureGPULink);
}

static byte dbg_block_views_label_drawn(ecs* world, entity label) {
    return zox_tst_ui_text_drawn(world, label) && dbg_block_views_panel_drawn(world, label);
}

static void dbg_block_views_clear(ecs* world) {
    for (int i = 0; i < dbg_block_views_count; i++) {
        zox_delete(dbg_block_views_clones[i]);
        zox_delete(dbg_block_views_labels[i]);
        zox_delete(dbg_block_views_depth_labels[i]);
    }
    for (byte d = 0; d < dbg_block_views_depths; d++) {
        zox_delete(dbg_block_views_models[d]);
    }
}

byte dbg_block_views_ready(ecs* world) {
    dbg_block_views_frames++;
    zox_tst_progress(dbg_block_views_stage * 1000 + dbg_block_views_kind * 10000 + dbg_block_views_frames);
    if (dbg_block_views_stage == 0) {
        zox_tst_waiting = "the app, then a realm to view its ores";
        if (!zox_tst_views_app_ready(world) || !zox_valid(zox_get_link(world, zox_players[0], CanvasLink)) ||
            !zox_valid(local_game)) {
            return 0;
        }
        if (!dbg_block_views_realm) {
            dbg_block_views_realm = spawn_realm(world, local_game, 666);
            zox_setv(dbg_block_views_realm, GenerateRealm, zox_generate_realm_start);
            return 0;
        }
        if (zox_getv(dbg_block_views_realm, GenerateRealm) || dbg_block_views_frames < 10) {
            return 0;
        }
        iter it = zox_children(world, dbg_block_views_realm);
        while (zox_children_next(it)) {
            for (int j = 0; j < it.count && dbg_block_views_ores_count < dbg_block_views_ores_max; j++) {
                if (zox_has(it.entities[j], BlockOre) && zox_valid(zox_get_link(world, it.entities[j], ModelLink))) {
                    dbg_block_views_ores[dbg_block_views_ores_count++] = it.entities[j];
                }
            }
        }
        // a camera a view, a grid of depths (rows) by angles (columns), each looking at the spot from a corner above
        //  (placed to fit each kind's model as it's shown, dbg_block_views_spawn_views)
        for (int i = 0; i < dbg_block_views_count; i++) {
            const float3 position = float3_add(dbg_block_views_spot, dbg_block_views_directions[i % dbg_block_views_angles]);
            const entity camera = spawn_viewport_camera(world, main_app, position, camera_look_at(position, dbg_block_views_spot),
                dbg_block_views_fov, viewport_grid_cell(i, dbg_block_views_angles, dbg_block_views_depths));
            zox_add(camera, CameraFilter);
            zox_setv(camera, Color, ((color) { 96, 96, 96, 255 }));
            dbg_block_views_cameras[i] = camera;
        }
        // the menu camera's view hidden, the canvas (the labels) kept
        const entity game_view = zox_valid(main_cameras[0]) ? zox_get_link(world, main_cameras[0], RenderTextureLink) : 0;
        if (zox_valid(game_view)) {
            zox_setv(game_view, Invisible, 1);
        }
        dbg_block_views_kind = dbg_block_views_next(world, -1);
        if (dbg_block_views_kind < 0) {
            zox_tst_check(0, "no block kind named [%s]", getenv("zox_tst_block"));
            return 1;
        }
        dbg_block_views_spawn_models(world, dbg_block_views_kind);
        dbg_block_views_stage = 1;
        dbg_block_views_frames = 0;
        return 0;
    }
    char name[48];
    dbg_block_views_label(world, dbg_block_views_kind, name, sizeof(name));
    if (dbg_block_views_stage == 1) {
        zox_tst_waiting = "a kind's models generated and built";
        for (byte d = 0; d < dbg_block_views_depths; d++) {
            if (!dbg_block_views_mesh(world, d)) {
                return 0;
            }
        }
        dbg_block_views_spawn_views(world, dbg_block_views_kind);
        dbg_block_views_passes = zox_tst_camera_render_passes;
        dbg_block_views_stage = 2;
        dbg_block_views_frames = 0;
        return 0;
    }
    if (dbg_block_views_stage == 2) {
        zox_tst_waiting = "a kind's views uploaded, its labels drawn, then its screenshot";
        for (int i = 0; i < dbg_block_views_count; i++) {
            const entity clone = dbg_block_views_clones[i];
            if ((zox_has(clone, MeshGPULink) && !zox_getv(clone, MeshGPULink).x) ||
                !dbg_block_views_label_drawn(world, dbg_block_views_labels[i]) ||
                !dbg_block_views_label_drawn(world, dbg_block_views_depth_labels[i])) {
                dbg_block_views_passes = zox_tst_camera_render_passes;
                return 0;
            }
        }
        if (zox_tst_camera_render_passes < dbg_block_views_passes + 2) {
            return 0;
        }
        // an ore's file: ore_<name>, its kind's otherwise, spaces to _
        char file[128];
        if (dbg_block_views_is_ore(dbg_block_views_kind)) {
            char ore[32];
            dbg_block_views_ore_name(world, dbg_block_views_ores[dbg_block_views_kind - zox_tst_block_vox_cases], ore, sizeof(ore));
            snprintf(file, sizeof(file), "ore_%s.bmp", ore);
        } else {
            snprintf(file, sizeof(file), "%s.bmp", name);
        }
        for (char* c = file; *c; c++) {
            *c = *c == ' ' ? '_' : *c;
        }
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(file));
        dbg_block_views_stage = 3;
        return 0;
    }
    zox_tst_waiting = "a kind's screenshot saved";
    if (zox_screenshot_request[0]) {
        return 0;
    }
    zox_log("[tst] block_views [%s] saved", name);
    dbg_block_views_clear(world);
    if (dbg_block_views_variant + 1 < dbg_block_views_variants(dbg_block_views_kind)) {
        dbg_block_views_variant++;
    } else {
        dbg_block_views_variant = 0;
        dbg_block_views_kind = dbg_block_views_next(world, dbg_block_views_kind);
        if (dbg_block_views_kind < 0) {
            return 1;
        }
    }
    dbg_block_views_spawn_models(world, dbg_block_views_kind);
    dbg_block_views_stage = 1;
    dbg_block_views_frames = 0;
    return 0;
}

// a big window, its 12 views 400 x 400 pixels, no game (an empty canvas)
void dbg_block_views_setup() {
    zox_tst_views_setup();
    zox_autostart = 0;
    window_size_override = (int2) { 1600, 1200 };
}

byte dbg_realm_blocks_ready(ecs* world);
void dbg_realm_blocks_setup();

void zox_tols_debug(ecs* world) {
    (void) world;
#ifndef zox_module_universe
    zox_tst_add("block_views", dbg_block_views_ready, NULL, 600);
    zox_tst_set_setup("block_views", dbg_block_views_setup, 0);
    zox_tst_set_app("block_views");
    zox_tst_set_tool("block_views");    // bsh/tools/view_blocks.sh
    zox_tst_add("realm_blocks", dbg_realm_blocks_ready, NULL, 600);
    zox_tst_set_setup("realm_blocks", dbg_realm_blocks_setup, 0);
    zox_tst_set_app("realm_blocks");
    zox_tst_set_tool("realm_blocks");   // bsh/tools/view_realm_blocks.sh
#endif
}
