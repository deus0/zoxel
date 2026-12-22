// tool: realm_blocks, a realm's blocks (as the game generates them, coloured by its realm) from many realm seeds, to
//  compare their colours and variety by eye
//  - bash bsh/tool.sh view_realm_blocks, then look at tst/debug/realm_blocks/realms.png (a row a realm seed)
//  - zox_tst_items=1: its items (not blocks) with models instead, the first 7 (bash bsh/tool.sh view_realm_items)
//  - zox_tst_realms=<n> realms (10), seeds 1 to n; each realm a screenshot: its blocks in a row, each from a corner
//    45 degrees round and above, so 3 sides show; labelled with the block and the realm's seed
//  - zox_tst_blocks="crate,snow": the blocks named (up to 7) in place of the ground's, a second of a name by its ID ("block_dirt_2")
//  - zox_tst_blocks=all: every kind of block it has, up to two of a name, a picture each 7 (realm_<seed>_<page>)
#define dbg_realm_blocks_kinds 7
#define dbg_realm_blocks_depth 5
const char* dbg_realm_blocks_names[dbg_realm_blocks_kinds] = { "grass", "dirt", "sand", "stone", "wood", "leaves", "road" };
byte dbg_realm_blocks_stage = 0;
int dbg_realm_blocks_page = 0;      // zox_tst_blocks=all's
int dbg_realm_blocks_seed = 0;
int dbg_realm_blocks_frames = 0;
uint dbg_realm_blocks_passes = 0;
entity dbg_realm_blocks_realm = 0;
entity dbg_realm_blocks_models[dbg_realm_blocks_kinds];
entity dbg_realm_blocks_cameras[dbg_realm_blocks_kinds];
entity dbg_realm_blocks_clones[dbg_realm_blocks_kinds];
entity dbg_realm_blocks_labels[dbg_realm_blocks_kinds];
char dbg_realm_blocks_texts[dbg_realm_blocks_kinds][24];

static int dbg_realm_blocks_count() {
    const char* count = getenv("zox_tst_realms");
    return count && count[0] ? int_max(1, atoi(count)) : 10;
}

// an entity's model with voxels (its ModelLink, or a group's first variant: grass), 0 if none
static entity dbg_realm_blocks_vox(ecs* world, entity e) {
    const entity model = zox_get_link(world, e, ModelLink);
    if (zox_valid(model) && zox_has(model, VoxelNode) && zox_has(model, NodeDepth)) {
        return model;
    }
    iter variants = zox_children(world, model);
    while (zox_valid(model) && zox_children_next(variants)) {
        for (int k = 0; k < variants.count; k++) {
            if (zox_has(variants.entities[k], VoxelNode) && zox_has(variants.entities[k], NodeDepth)) {
                return variants.entities[k];
            }
        }
    }
    return 0;
}

// the index'th block's name to show: zox_tst_blocks' (comma separated), else the default's
static const char* dbg_realm_blocks_name(int index) {
    static char name[24];
    const char* names = getenv("zox_tst_blocks");
    if (!names || !names[0]) {
        return dbg_realm_blocks_names[index];
    }
    for (int i = 0; i < index && names; i++) {
        names = strchr(names, ',');
        names = names ? names + 1 : NULL;
    }
    snprintf(name, sizeof(name), "%.*s", names ? (int) strcspn(names, ",") : 0, names ? names : "");
    return name;
}

// zox_tst_items=1: the realm's items (not blocks) with models in place of its blocks
static byte dbg_realm_blocks_items() {
    const char* items = getenv("zox_tst_items");
    return items && items[0] == '1';
}

static byte dbg_realm_blocks_all() {
    const char* names = getenv("zox_tst_blocks");
    return names && !strcmp(names, "all");
}

// the index'th of a realm's blocks with a model, in its order, the third and later of a name left out; labelled its ID
static entity dbg_realm_blocks_any(ecs* world, entity realm, int index, char* label, int size) {
    const BlockLinks* blocks = zox_get(realm, BlockLinks);
    int found = 0;
    for (int i = 0; i < blocks->length; i++) {
        const entity e = blocks->value[i];
        if (!zox_valid(e) || !zox_has(e, ZoxName) || !dbg_realm_blocks_vox(world, e)) {
            continue;
        }
        int same = 0;
        for (int j = 0; j < i; j++) {
            const entity e2 = blocks->value[j];
            same += zox_valid(e2) && zox_has(e2, ZoxName) && !strcmp(zox_getv(e2, ZoxName), zox_getv(e, ZoxName));
        }
        if (same < 2 && found++ == index) {
            const char* id = zox_get_name(e);
            snprintf(label, size, "%s", id && !strncmp(id, "block_", 6) ? id + 6 : zox_getv(e, ZoxName));
            return dbg_realm_blocks_vox(world, e);
        }
    }
    snprintf(label, size, "none");
    return 0;
}

// a view's realm entity: the block named, or the index'th item with a model; its name to label
static entity dbg_realm_blocks_model(ecs* world, entity realm, int index, char* label, int size) {
    if (dbg_realm_blocks_all()) {
        return dbg_realm_blocks_any(world, realm, dbg_realm_blocks_page * dbg_realm_blocks_kinds + index, label, size);
    }
    int found = 0;
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int j = 0; j < it.count; j++) {
            const entity e = it.entities[j];
            if (!zox_has(e, ZoxName)) {
                continue;
            }
            const char* id = zox_get_name(e);
            const byte wanted = dbg_realm_blocks_items() ?
                zox_has(e, Item) && !zox_has(e, Block) && !zox_has(e, ItemBlock) && dbg_realm_blocks_vox(world, e) && found++ == index :
                !strcmp(zox_getv(e, ZoxName), dbg_realm_blocks_name(index)) ||
                    (id && !strcmp(id, dbg_realm_blocks_name(index)));
            if (wanted) {
                snprintf(label, size, "%s", zox_getv(e, ZoxName));
                return dbg_realm_blocks_vox(world, e);
            }
        }
    }
    snprintf(label, size, "%s", dbg_realm_blocks_items() ? "none" : dbg_realm_blocks_name(index));
    return 0;
}

// a model's mesh at the tool's depth, once generated and built, else 0
static entity dbg_realm_blocks_mesh(ecs* world, entity model) {
    if (!zox_valid(model) || zox_has(model, Generating)) {
        return 0;
    }
    const entity mesh = get_lodded_model(world, model, dbg_realm_blocks_depth);
    const entity see_through = zox_valid(mesh) ? mesh_see_through_of(world, mesh) : 0;     // a potion's glass
    return zox_valid(mesh) && !zox_has(mesh, BuildMesh) && mesh_index_count(world, mesh) &&
        (!see_through || !zox_has(see_through, BuildMesh)) ? mesh : 0;
}

// each block a copy of its mesh at the spot, its camera from a corner far enough it fits, and its label
static void dbg_realm_blocks_spawn_views(ecs* world) {
    const entity canvas = zox_get_link(world, zox_players[0], CanvasLink);
    const int2 screen = zox_getv(main_app, WindowSize);
    const int cell = screen.x / dbg_realm_blocks_kinds, margin = 6 * ui_scale, half = 7 * ui_scale;
    const float3 direction = float3_normalize((float3) { 1, 1.2f, 1 });
    for (int i = 0; i < dbg_realm_blocks_kinds; i++) {
        const entity mesh = dbg_realm_blocks_mesh(world, dbg_realm_blocks_models[i]);
        dbg_realm_blocks_clones[i] = dbg_realm_blocks_labels[i] = 0;
        if (!mesh) {
            continue;
        }
        float3 centre;
        float radius;
        zox_tst_model_views_bounds(world, mesh, &centre, &radius);
        const entity clone = spawn_mesh3_clone(world, mesh);
        zox_add(clone, VoxMesh);
        zox_set_unique_name(clone, "realm_blocks_model");
        zox_setv(clone, Position3D, float3_subtract(dbg_block_views_spot, centre));
        zox_setv(clone, Rotation3D, quaternion_identity);
        zox_setv(clone, Scale1, 1);
        const entity camera = dbg_realm_blocks_cameras[i];
        const float distance = radius / sinf(dbg_block_views_fov * 0.5f * degreesToRadians) * 1.1f;
        const float3 position = float3_add(dbg_block_views_spot, float3_scale(direction, distance));
        zox_setv(camera, Position3D, position);
        zox_setv(camera, Rotation3D, camera_look_at(position, dbg_block_views_spot));
        zox_setv(camera, CameraNearDistance, distance - radius * 1.2f);
        zox_setv(camera, CameraFarDistance, distance + radius * 1.2f);
        zox_link(world, clone, CameraRenderer, camera);
        const entity glass = spawn_mesh3_clone_see_through(world, mesh, clone);
        if (glass) {
            zox_link(world, glass, CameraRenderer, camera);
        }
        dbg_realm_blocks_clones[i] = clone;
        char text[32];
        snprintf(text, sizeof(text), "%s %i", dbg_realm_blocks_texts[i], dbg_realm_blocks_seed);
        dbg_realm_blocks_labels[i] = dbg_block_views_spawn_label(world, canvas,
            (int2) { (i + 1) * cell - margin, margin + half }, text, zox_alignment_right);
    }
}

static void dbg_realm_blocks_clear(ecs* world) {
    for (int i = 0; i < dbg_realm_blocks_kinds; i++) {
        zox_delete_safe(dbg_realm_blocks_models[i]);
        dbg_realm_blocks_models[i] = 0;
        if (dbg_realm_blocks_clones[i]) {
            zox_delete(dbg_realm_blocks_clones[i]);
            zox_delete(dbg_realm_blocks_labels[i]);
        }
    }
}

// the next realm seed's realm spawned and generating, 0 past the last
static byte dbg_realm_blocks_next(ecs* world) {
    if (++dbg_realm_blocks_seed > dbg_realm_blocks_count()) {
        return 0;
    }
    dbg_realm_blocks_realm = spawn_realm(world, local_game, dbg_realm_blocks_seed);
    realm_generate_start(world, dbg_realm_blocks_realm);
    dbg_realm_blocks_stage = 1;
    dbg_realm_blocks_frames = 0;
    dbg_realm_blocks_page = 0;
    return 1;
}

byte dbg_realm_blocks_ready(ecs* world) {
    dbg_realm_blocks_frames++;
    zox_tst_progress(dbg_realm_blocks_stage * 1000 + dbg_realm_blocks_seed * 10000 + dbg_realm_blocks_frames);
    if (dbg_realm_blocks_stage == 0) {
        zox_tst_waiting = "the app";
        if (!zox_tst_views_app_ready(world) || !zox_valid(zox_get_link(world, zox_players[0], CanvasLink)) ||
            !zox_valid(local_game)) {
            return 0;
        }
        // a camera a block, a row of them, each looking at the spot (placed to fit each block as it's shown)
        for (int i = 0; i < dbg_realm_blocks_kinds; i++) {
            const float3 position = float3_add(dbg_block_views_spot, (float3) { 1, 1.2f, 1 });
            const entity camera = spawn_viewport_camera(world, main_app, position, camera_look_at(position, dbg_block_views_spot),
                dbg_block_views_fov, viewport_grid_cell(i, dbg_realm_blocks_kinds, 1));
            zox_add(camera, CameraFilter);
            zox_setv(camera, Color, ((color) { 96, 96, 96, 255 }));
            dbg_realm_blocks_cameras[i] = camera;
        }
        const entity game_view = zox_valid(main_cameras[0]) ? zox_get_link(world, main_cameras[0], RenderTextureLink) : 0;
        if (zox_valid(game_view)) {
            zox_add(game_view, Invisible);
        }
        dbg_realm_blocks_next(world);
        return 0;
    }
    if (dbg_realm_blocks_stage == 1) {
        zox_tst_waiting = "a realm generated, its blocks' models built";
        if (realm_generating(world, dbg_realm_blocks_realm) || dbg_realm_blocks_frames < 10) {
            return 0;
        }
        // the realm's models have voxels but no meshes (the terrain bakes them): each copied into a model of lods
        byte copied = 0;
        for (int i = 0; i < dbg_realm_blocks_kinds; i++) {
            copied |= dbg_realm_blocks_models[i] != 0;
        }
        if (!copied) {
            for (int i = 0; i < dbg_realm_blocks_kinds; i++) {
                const entity source = dbg_realm_blocks_model(world, dbg_realm_blocks_realm, i, dbg_realm_blocks_texts[i],
                    sizeof(dbg_realm_blocks_texts[i]));
                if (!zox_valid(source)) {
                    continue;   // none (fewer items): left blank
                }
                if (zox_has(source, Generating)) {
                    for (int j = 0; j < i; j++) {
                        zox_delete_safe(dbg_realm_blocks_models[j]);    // 0 if one was left blank
                        dbg_realm_blocks_models[j] = 0;
                    }
                    return 0;
                }
                const entity copy = spawn_vox_lods(world, 0, dbg_realm_blocks_texts[i], zox_getv(source, NodeDepth), NULL);
                zox_setv(copy, CloneVox, 1);
                zox_set_link(world, copy, CloneVoxLink, source);
                if (zox_has(source, MaterialIDs)) {     // its see through voxels (a potion's glass) too
                    const MaterialIDs* ids = zox_get(source, MaterialIDs);
                    const entity solid = get_lodded_model(world, source, dbg_realm_blocks_depth);
                    const entity material = zox_get_link(world, mesh_see_through_of(world, solid), MaterialLink);
                    set_new_vox_lods_materials(world, copy, zox_getv(source, NodeDepth), ids->value, ids->length, material, NULL);
                }
                dbg_realm_blocks_models[i] = copy;
            }
            return 0;
        }
        for (int i = 0; i < dbg_realm_blocks_kinds; i++) {
            // one never built (grass's variants, built as the terrain uses them) left out after a while
            if (dbg_realm_blocks_models[i] && !dbg_realm_blocks_mesh(world, dbg_realm_blocks_models[i]) &&
                dbg_realm_blocks_frames < 6000) {
                static char waiting[64];
                snprintf(waiting, sizeof(waiting), "realm %i's %s %s", dbg_realm_blocks_seed, dbg_realm_blocks_texts[i],
                    dbg_realm_blocks_models[i] ? "mesh built" : "block (none by that name)");
                zox_tst_waiting = waiting;
                return 0;
            }
        }
        dbg_realm_blocks_spawn_views(world);
        dbg_realm_blocks_passes = zox_tst_camera_render_passes;
        dbg_realm_blocks_stage = 2;
        return 0;
    }
    if (dbg_realm_blocks_stage == 2) {
        zox_tst_waiting = "a realm's views uploaded, its labels drawn, then its screenshot";
        for (int i = 0; i < dbg_realm_blocks_kinds; i++) {
            const entity clone = dbg_realm_blocks_clones[i];
            if (!clone) {
                continue;
            }
            if ((zox_has(clone, MeshGPULink) && !zox_getv(clone, MeshGPULink).x) ||
                !dbg_block_views_label_drawn(world, dbg_realm_blocks_labels[i])) {
                dbg_realm_blocks_passes = zox_tst_camera_render_passes;
                return 0;
            }
        }
        if (zox_tst_camera_render_passes < dbg_realm_blocks_passes + 2) {
            return 0;
        }
        char file[32];
        if (dbg_realm_blocks_all()) {
            snprintf(file, sizeof(file), "realm_%02i_%02i.bmp", dbg_realm_blocks_seed, dbg_realm_blocks_page);
        } else {
            snprintf(file, sizeof(file), "realm_%02i.bmp", dbg_realm_blocks_seed);
        }
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(file));
        dbg_realm_blocks_stage = 3;
        return 0;
    }
    zox_tst_waiting = "a realm's screenshot saved";
    if (zox_screenshot_request[0]) {
        return 0;
    }
    zox_log("[tst] realm_blocks [%i] saved", dbg_realm_blocks_seed);
    dbg_realm_blocks_clear(world);
    char label[24];
    if (dbg_realm_blocks_all() && dbg_realm_blocks_any(world, dbg_realm_blocks_realm,
        (dbg_realm_blocks_page + 1) * dbg_realm_blocks_kinds, label, sizeof(label)))
    {
        dbg_realm_blocks_page++;
        dbg_realm_blocks_stage = 1;
        dbg_realm_blocks_frames = 0;
        return 0;
    }
    return !dbg_realm_blocks_next(world);
}

// a wide window, a row of 7 views 250 pixels square, no game (an empty canvas)
void dbg_realm_blocks_setup() {
    zox_tst_views_setup();
    zox_autostart = 0;
    window_size_override = (int2) { 1750, 250 };
}
