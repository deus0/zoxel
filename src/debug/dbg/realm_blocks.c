// --blocks <names>: pictures of a realm's blocks, from many realms, to compare their shapes and colours by eye
//  - bash bsh/tool.sh view_realm_blocks (doc/engine/tools.md)
//  - names: a list ("crate,snow", a second of a name by its ID, block_dirt_2), all (every block it has, up to two of a
//    name), or items (its items that aren't blocks)
//  - --blocks-realms <n>: realms of seeds 1 to n; --blocks-out <folder>: realm_<seed>_<page>.bmp each, 7 a page
//  - each from a corner 45 degrees round and above, so 3 sides show; labelled with its name and its realm's seed
#define realm_blocks_view_depth 5
#define realm_blocks_view_settle 10     // frames for a new realm's blocks to be indexed
#define realm_blocks_view_drawn 40      // frames for labels and meshes to be made and on the gpu
#define realm_blocks_view_wait 6000     // frames until a model never built is left out (grass's variants)

// an entity's model with voxels (its ModelLink, or a group's first variant: grass), 0 if none
static entity realm_blocks_view_vox(ecs* world, entity e) {
    const entity model = zox_get_link(world, e, ModelLink);
    if (zox_valid(model) && zox_has(model, VoxelNode) && zox_has(model, NodeDepth)) {
        return model;
    }
    iter variants = zox_children(world, model);
    while (zox_valid(model) && zox_children_next(variants)) {
        for (int k = 0; k < variants.count; k++) {
            if (zox_has(variants.entities[k], VoxelNode) && zox_has(variants.entities[k], NodeDepth)) {
                const entity variant = variants.entities[k];
                zox_children_end(variants);
                return variant;
            }
        }
    }
    return 0;
}

// the realm's child of a name or ID
static entity realm_blocks_view_named(ecs* world, entity realm, const char* name) {
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            const char* id = zox_getn(e);
            if (zox_has(e, ZoxName) && (!strcmp(zox_getv(e, ZoxName), name) || (id && !strcmp(id, name)))) {
                zox_children_end(it);
                return e;
            }
        }
    }
    return 0;
}

// the index'th of its blocks or its items with a model, the third and later of a name left out
static entity realm_blocks_view_any(ecs* world, entity realm, byte items, int index) {
    entity_array_d* list = zox_children_collect(world, realm, items ? zox_id(Item) : zox_id(Block));
    entity found = 0;
    int count = 0;
    for (uint i = 0; i < list->size && !found; i++) {
        const entity e = list->data[i];
        if (!zox_has(e, ZoxName) || !realm_blocks_view_vox(world, e) ||
            (items && (zox_has(e, Block) || zox_has(e, ItemBlock)))) {
            continue;
        }
        int same = 0;
        for (uint j = 0; j < i; j++) {
            same += zox_has(list->data[j], ZoxName) && !strcmp(zox_getv(list->data[j], ZoxName), zox_getv(e, ZoxName));
        }
        if (same < 2 && count++ == index) {
            found = e;
        }
    }
    dispose_entity_array_d(list);
    return found;
}

// the index'th to draw and its label; past the last, no label
static entity realm_blocks_view_pick(ecs* world, const realm_blocks_view* view, int index, char* label, int size) {
    label[0] = 0;
    entity e;
    if (!strcmp(view->names, "all") || !strcmp(view->names, "items")) {
        e = realm_blocks_view_any(world, view->realm, view->names[0] == 'i', index);
        if (e) {
            const char* id = zox_getn(e);
            snprintf(label, size, "%s", id && !strncmp(id, "block_", 6) ? id + 6 : zox_getv(e, ZoxName));
        }
        return e;
    }
    const char* name = view->names;
    for (int i = 0; i < index && name; i++) {
        name = strchr(name, ',');
        name = name ? name + 1 : NULL;
    }
    if (!name) {
        return 0;
    }
    snprintf(label, size, "%.*s", (int) strcspn(name, ","), name);
    e = realm_blocks_view_named(world, view->realm, label);
    if (!e) {
        zox_logw("[blocks] realm [%i] has no [%s]", view->seed, label);
    }
    return e;
}

// a model's mesh, once generated and built, else 0
static entity realm_blocks_view_mesh(ecs* world, entity model) {
    if (!zox_valid(model) || zox_has(model, Generating)) {
        return 0;
    }
    const entity mesh = get_lodded_model(world, model, realm_blocks_view_depth);
    const entity see_through = zox_valid(mesh) ? mesh_see_through_of(world, mesh) : 0;     // a potion's glass
    return zox_valid(mesh) && !zox_has(mesh, BuildMesh) && mesh_index_count(world, mesh) &&
        (!see_through || !zox_has(see_through, BuildMesh)) ? mesh : 0;
}

// a camera a block, a row of them; the menu and its view hidden
static void realm_blocks_view_begin(ecs* world, realm_blocks_view* view) {
    for (int i = 0; i < realm_blocks_row; i++) {
        const entity camera = spawn_viewport_camera(world, main_app, dbg_view_spot, quaternion_identity, dbg_view_fov,
            viewport_grid_cell(i, realm_blocks_row, 1));
        zox_add(camera, CameraFilter);
        zox_setv(camera, Color, ((color) { 96, 96, 96, 255 }));
        view->cameras[i] = camera;
    }
    zox_delete(zox_get_link(world, zox_players[0], MenuStart));
    const entity menu = zox_get_link(world, main_cameras[0], RenderTextureLink);
    if (zox_valid(menu)) {
        zox_add(menu, Invisible);
    }
}

// a stage of it, its frames from 0
static void realm_blocks_view_stage(realm_blocks_view* view, byte stage) {
    view->stage = stage;
    view->frames = 0;
}

static void realm_blocks_view_realm(ecs* world, realm_blocks_view* view) {
    view->seed++;
    view->page = 0;
    view->realm = spawn_realm(world, local_game, view->seed);
    realm_generate_start(world, view->realm);
    realm_blocks_view_stage(view, 1);
}

// the realm's models have voxels but no meshes (the terrain bakes them): each copied into a model of lods; 0 if any
//  still generates
static byte realm_blocks_view_copy(ecs* world, realm_blocks_view* view) {
    entity sources[realm_blocks_row];
    for (int i = 0; i < realm_blocks_row; i++) {
        const entity e = realm_blocks_view_pick(world, view, view->page * realm_blocks_row + i, view->texts[i],
            sizeof(view->texts[i]));
        sources[i] = e ? realm_blocks_view_vox(world, e) : 0;
        if (sources[i] && zox_has(sources[i], Generating)) {
            return 0;
        }
    }
    for (int i = 0; i < realm_blocks_row; i++) {
        const entity source = sources[i];
        view->models[i] = 0;
        if (!source) {
            continue;
        }
        const byte depth = zox_getv(source, NodeDepth);
        const entity copy = spawn_vox_lods(world, 0, view->texts[i], depth, NULL);
        zox_setv(copy, CloneVox, 1);
        zox_set_link(world, copy, CloneVoxLink, source);
        if (zox_has(source, MaterialIDs)) {     // its see through voxels (a potion's glass) too
            const MaterialIDs* ids = zox_get(source, MaterialIDs);
            const entity solid = get_lodded_model(world, source, realm_blocks_view_depth);
            const entity material = zox_get_link(world, mesh_see_through_of(world, solid), MaterialLink);
            set_new_vox_lods_materials(world, copy, depth, ids->value, ids->length, material, NULL);
        }
        view->models[i] = copy;
    }
    return 1;
}

// each a copy of its mesh at the spot, its camera from a corner far enough it fits, and its label
static void realm_blocks_view_show(ecs* world, realm_blocks_view* view) {
    const entity canvas = zox_get_link(world, zox_players[0], CanvasLink);
    const int cell = zox_getv(main_app, WindowSize).x / realm_blocks_row, margin = 6 * ui_scale, half = 7 * ui_scale;
    const float3 direction = float3_normalize((float3) { 1, 1.2f, 1 });
    for (int i = 0; i < realm_blocks_row; i++) {
        const entity mesh = realm_blocks_view_mesh(world, view->models[i]), camera = view->cameras[i];
        view->clones[i] = view->labels[i] = 0;
        if (!mesh) {
            continue;
        }
        float3 centre;
        float radius;
        mesh_bounds(world, mesh, &centre, &radius);
        const entity clone = spawn_mesh3_clone(world, mesh);
        zox_add(clone, VoxMesh);
        zox_set_unique_name(clone, "realm_blocks_model");
        zox_setv(clone, Position3D, float3_subtract(dbg_view_spot, centre));
        zox_setv(clone, Rotation3D, quaternion_identity);
        zox_setv(clone, Scale1, 1);
        zox_link(world, clone, CameraRenderer, camera);
        const entity glass = spawn_mesh3_clone_see_through(world, mesh, clone);
        if (glass) {
            zox_link(world, glass, CameraRenderer, camera);
        }
        view->clones[i] = clone;
        const float distance = radius / sinf(dbg_view_fov * 0.5f * degreesToRadians) * 1.1f;
        const float3 position = float3_add(dbg_view_spot, float3_scale(direction, distance));
        zox_setv(camera, Position3D, position);
        zox_setv(camera, Rotation3D, camera_look_at(position, dbg_view_spot));
        zox_setv(camera, CameraNearDistance, distance - radius * 1.2f);
        zox_setv(camera, CameraFarDistance, distance + radius * 1.2f);
        char text[40];
        snprintf(text, sizeof(text), "%s %i", view->texts[i], view->seed);
        const byte font_size = int_min(7 * ui_scale, (cell - margin * 3) / (int) strlen(text));     // a long name fits
        view->labels[i] = spawn_view_label(world, canvas, (int2) { (i + 1) * cell - margin, margin + half }, text,
            font_size, zox_alignment_right);
    }
}

static void realm_blocks_view_clear(ecs* world, const realm_blocks_view* view) {
    for (int i = 0; i < realm_blocks_row; i++) {
        zox_delete_safe(view->models[i]);
        zox_delete_safe(view->clones[i]);
        zox_delete_safe(view->labels[i]);
    }
}

// its stages: the app ready, a realm generated and its blocks copied, their meshes built and shown, drawn, saved
static void realm_blocks_view_step(ecs* world, entity e, realm_blocks_view* view) {
    view->frames++;
    if (view->stage == 0) {
        if (zox_valid(main_app) && zox_has(main_app, ShadersReady) && zox_valid(local_game) && zox_valid(main_cameras[0]) &&
            zox_valid(zox_get_link(world, zox_players[0], MenuStart))) {
            realm_blocks_view_begin(world, view);
            realm_blocks_view_realm(world, view);
        }
    } else if (view->stage == 1) {
        if (!realm_generating(world, view->realm) && view->frames >= realm_blocks_view_settle &&
            realm_blocks_view_copy(world, view)) {
            realm_blocks_view_stage(view, 2);
        }
    } else if (view->stage == 2) {
        for (int i = 0; i < realm_blocks_row; i++) {
            if (view->models[i] && !realm_blocks_view_mesh(world, view->models[i])) {
                if (view->frames < realm_blocks_view_wait) {
                    return;
                }
                zox_logw("[blocks] realm [%i]'s [%s] never built, left out", view->seed, view->texts[i]);
            }
        }
        realm_blocks_view_show(world, view);
        realm_blocks_view_stage(view, 3);
    } else if (view->stage == 3) {
        if (view->frames == realm_blocks_view_drawn) {
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s/realm_%02i_%02i.bmp", view->out, view->seed,
                view->page);
            realm_blocks_view_stage(view, 4);
        }
    } else if (!zox_screenshot_request[0]) {
        zox_log("[blocks] realm [%i] page [%i] saved", view->seed, view->page);
        realm_blocks_view_clear(world, view);
        char label[24];
        realm_blocks_view_pick(world, view, (view->page + 1) * realm_blocks_row, label, sizeof(label));
        if (label[0]) {
            view->page++;
            realm_blocks_view_stage(view, 1);
        } else if (view->seed < view->realms) {
            realm_blocks_view_realm(world, view);
        } else {
            zox_remove(e, ViewRealmBlocks);
            engine_end();
        }
    }
}

void realm_blocks_view_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(RealmBlocksView);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(RealmBlocksView, view);
        realm_blocks_view_step(world, e, &view->value);
    }
    zox_sys_on_end();
} zoxd_system(realm_blocks_view_system);

// its launch arguments, into its component
static void realm_blocks_view_argument(ecs* world, const char* arg, const char* text) {
    const entity e = zox_lookup(world, "realm_blocks_view");
    realm_blocks_view* view = &zox_getm(e, RealmBlocksView)->value;
    if (!strcmp(arg, "--blocks")) {
        snprintf(view->names, sizeof(view->names), "%s", text[0] ? text : "all");
        zox_add(e, ViewRealmBlocks);
    } else if (!strcmp(arg, "--blocks-realms")) {
        view->realms = int_max(1, atoi(text));
    } else if (!strcmp(arg, "--blocks-out")) {
        snprintf(view->out, sizeof(view->out), "%s", text);
    }
}

static void spawn_realm_blocks_view(ecs* world) {
    zox_system_1(
        realm_blocks_view_system,
        zoxp_dbg_end,
        [out] debug.RealmBlocksView,
        [none] debug.ViewRealmBlocks
    );
    static const char* launch_args[] = { "--blocks", "--blocks-realms", "--blocks-out" };
    spawn_launch_args(world, zox_lookup(world, "debug"), launch_args, 3);
    const entity e = zox_new();
    zox_set_name(e, "realm_blocks_view");
    zox_set(e, RealmBlocksView, { { .realms = 1, .out = "." } });
}
