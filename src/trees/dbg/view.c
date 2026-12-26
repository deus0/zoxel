// --trees <realm seed>:<tree seeds>:<folder>: pictures of trees in a grid, a cell a block (bash bsh/tool.sh view_voxel_trees)
//  - trees.bmp: every seed side by side from the front, as big as each other
//  - front.bmp, corner.bmp: the first by itself
//  - sway_00.bmp on: the first swaying in the wind, trees_sway_frames of them, trees_sway_apart seconds apart
//  - each labelled with its seed and its size in blocks (wide, high, deep); logged: its voxels, vertices and memory
#define trees_view_settle 10        // frames for a new realm's blocks to be indexed
#define trees_view_drawn 40         // frames for labels and meshes to be made and on the gpu
#define trees_view_fov 16            // nearly flat, so cells are as big all over
static const float3 trees_view_spot = { 0, 400, 0 };    // over the menu's torches
#define trees_sway_frames 40
#define trees_sway_apart 0.1         // seconds
#define trees_sway_still 1e-9        // a frame while one's drawn and saved
#define trees_sway_drawn 3           // frames for its bones to be posed and drawn
enum { trees_page_row, trees_page_front, trees_page_corner, trees_page_sway };
static const char* const trees_page_names[] = { "trees", "front", "corner", "sway" };

typedef struct {
    int voxels, seen, nodes;
    int3 lower, upper;              // its voxels', upper past the last
} TreeCount;

static void tree_count(const VoxelNode* node, int3 at, int size, TreeCount* count) {
    count->nodes++;
    if (has_children_VoxelNode(node)) {
        const VoxelNode* kids = get_children_VoxelNode(node);
        for (byte i = 0; i < octree_length; i++) {
            const int3 kid = octree_child_position_int3(at, i);
            tree_count(&kids[i], kid, size / 2, count);
        }
    } else if (node->value) {
        const int3 lower = int3_scale(at, size), upper = int3_add(lower, int3_single(size));
        count->voxels += size * size * size;
        count->lower = int3_min_each(count->lower, lower);
        count->upper = int3_max_each(count->upper, upper);
    }
}

static entity tree_mesh(ecs* world, entity model) {
    const entity mesh = zox_has(model, Generating) ? 0 : get_lodded_model(world, model, tree_depth);
    return zox_valid(mesh) && !zox_has(mesh, BuildMesh) && mesh_index_count(world, mesh) ? mesh : 0;
}

// the blocks its voxels are in, their edges in blocks from its cube's middle: its trunk's in the middle of one
static void tree_blocks_box(const TreeCount* count, float3* lower, float3* upper) {
    const float block = octree_size(tree_depth) / tree_blocks, half = tree_blocks * 0.5f;
    *lower = (float3) { floorf(count->lower.x / block - half + 0.5f) - 0.5f, -half, floorf(count->lower.z / block - half + 0.5f) - 0.5f };
    *upper = (float3) { ceilf(count->upper.x / block - half + 0.5f) - 0.5f, ceilf(count->upper.y / block) - half,
        ceilf(count->upper.z / block - half + 0.5f) - 0.5f };
}

static TreeCount tree_counted(ecs* world, entity model) {
    TreeCount count = { .lower = int3_single(octree_size(tree_depth)) };
    tree_count(zox_get(model, VoxelNode), int3_zero, octree_size(tree_depth), &count);
    return count;
}

// blocks from the middle of a tree's cube to the world
static inline float3 trees_view_place(float3 blocks) {
    return float3_add(trees_view_spot, float3_scale(blocks, default_vox_scale));
}

static void trees_view_line(ecs* world, entity camera, float3 a, float3 b) {
    const entity e = spawn_line3_alpha(world, trees_view_place(a), trees_view_place(b), 90, 0,
        (color) { 190, 198, 212, 255 });
    zox_link(world, e, CameraRenderer, camera);
    zox_add(e, TreesViewPage);
}

// the floor and the wall behind, in blocks, and from a corner the one on its left (edge on from the front)
static void trees_view_grid(ecs* world, entity camera, float3 lower, float3 upper, byte corner) {
    const float back = lower.z, left = lower.x;
    for (float x = lower.x; x <= upper.x; x++) {
        trees_view_line(world, camera, (float3) { x, lower.y, lower.z }, (float3) { x, lower.y, upper.z });
        trees_view_line(world, camera, (float3) { x, lower.y, back }, (float3) { x, upper.y, back });
    }
    for (float z = lower.z; z <= upper.z; z++) {
        trees_view_line(world, camera, (float3) { lower.x, lower.y, z }, (float3) { upper.x, lower.y, z });
        if (corner) {
            trees_view_line(world, camera, (float3) { left, lower.y, z }, (float3) { left, upper.y, z });
        }
    }
    for (float y = lower.y; y <= upper.y; y++) {
        trees_view_line(world, camera, (float3) { lower.x, y, back }, (float3) { upper.x, y, back });
        if (corner) {
            trees_view_line(world, camera, (float3) { left, y, lower.z }, (float3) { left, y, upper.z });
        }
    }
}

// one tree in its part of the window, high blocks from its top to its bottom
static void trees_view_tree(ecs* world, trees_view* view, int index, int cells, float high) {
    const entity model = view->models[index], mesh = tree_mesh(world, model);
    const TreeCount count = tree_counted(world, model);
    float3 lower, upper;
    tree_blocks_box(&count, &lower, &upper);
    const float3 middle = float3_scale(float3_add(lower, upper), 0.5f);
    const float3 aim = { middle.x, lower.y + high * 0.46f, middle.z };
    const float3 way = float3_normalize(view->page == trees_page_corner ? (float3) { 0.75f, 0.42f, 1 } : (float3) { 0, 0.06f, 1 });
    const float distance = high * 0.5f / tanf(trees_view_fov * 0.5f * degreesToRadians) * default_vox_scale;
    const float3 target = trees_view_place(aim), position = float3_add(target, float3_scale(way, distance));
    const entity camera = spawn_viewport_camera(world, main_app, position, camera_look_at(position, target), trees_view_fov,
        viewport_grid_cell(index, cells, 1));
    zox_add(camera, CameraFilter);
    zox_add(camera, TreesViewPage);
    zox_setv(camera, Color, ((color) { 74, 82, 96, 255 }));
    zox_setv(camera, CameraNearDistance, distance - 8);
    zox_setv(camera, CameraFarDistance, distance + 12);
    if (view->page == trees_page_sway) {
        view->body = spawn_limbs_body(world, model, trees_view_spot, quaternion_identity);
        zox_add(view->body, TreesViewPage);
        zox_link(world, view->body, CameraRenderer, camera);
    } else {
        const entity clone = spawn_mesh3_clone(world, mesh);
        zox_add(clone, VoxMesh);
        zox_add(clone, TreesViewPage);
        zox_setv(clone, Position3D, trees_view_spot);
        zox_setv(clone, Rotation3D, quaternion_identity);
        zox_setv(clone, Scale1, 1);
        zox_link(world, clone, CameraRenderer, camera);
    }
    trees_view_grid(world, camera, lower, upper, view->page == trees_page_corner);
    if (view->page == trees_page_sway) {
        return;     // no label: its frames are cut to the tree
    }
    const int3 size = { (int) (upper.x - lower.x), (int) (upper.y - lower.y), (int) (upper.z - lower.z) };
    char text[48];
    snprintf(text, sizeof(text), "seed %i  %i x %i x %i", view->seeds[index], size.x, size.y, size.z);
    const int2 window = zox_getv(main_app, WindowSize);
    const int cell = window.x / cells, margin = 6 * ui_scale;
    const byte font_size = int_min(9 * ui_scale, (cell - margin * 3) / (int) strlen(text));
    const entity canvas = zox_get_link(world, zox_players[0], CanvasLink);
    const entity label = spawn_view_label(world, canvas, (int2) { (index + 1) * cell - margin, window.y - margin - font_size }, text, font_size,
        zox_alignment_right);
    zox_add(label, TreesViewPage);
    if (view->page == trees_page_row) {
        const int vertices = mesh_index_count(world, mesh) / 6 * 4;
        zox_log("[trees] seed [%i] [%i x %i x %i] blocks, [%i] voxels, [%i] vertices, octree [%i] KB, limbs [%i]", view->seeds[index],
            size.x, size.y, size.z, count.voxels, vertices, count.nodes * (int) sizeof(VoxelNode) / 1024,
            zox_get(model, ModelLimbs)->length);
    }
}

static void trees_view_page(ecs* world, trees_view* view) {
    const int cells = view->page == trees_page_row ? view->count : 1;
    const int2 window = zox_getv(main_app, WindowSize);
    const float narrow = (float) window.y * cells / window.x;
    float high = 0;
    for (int i = 0; i < cells; i++) {
        const TreeCount count = tree_counted(world, view->models[i]);
        float3 lower, upper;
        tree_blocks_box(&count, &lower, &upper);
        high = fmaxf(high, fmaxf(upper.y - lower.y + 1, (upper.x - lower.x) * narrow));
    }
    for (int i = 0; i < cells; i++) {
        trees_view_tree(world, view, i, cells, high * (view->page == trees_page_corner ? 1.3f : 1.1f));
    }
}

// the realm's nth wood, round again past the last
static entity trees_view_wood(ecs* world, entity realm, int index) {
    entity_array_d* list = zox_children_collect(world, realm, zox_id(BlockWood));
    const entity e = list->size ? list->data[index % list->size] : 0;
    dispose_entity_array_d(list);
    return e;
}

static entity trees_view_leaves(ecs* world, entity realm, entity wood) {
    entity_array_d* list = zox_children_collect(world, realm, zox_id(BlockLeaves));
    entity e = 0;
    for (uint i = 0; i < list->size && !e; i++) {
        e = zox_get_link(world, list->data[i], BlockFamilyLink) == wood ? list->data[i] : 0;
    }
    dispose_entity_array_d(list);
    return e;
}

static void trees_view_stage(trees_view* view, byte stage) {
    view->stage = stage;
    view->frames = 0;
}

static void trees_view_begin(ecs* world, trees_view* view) {
    zox_delete(zox_get_link(world, zox_players[0], MenuStart));
    const entity menu = zox_get_link(world, main_cameras[0], RenderTextureLink);
    if (zox_valid(menu)) {
        zox_add(menu, Invisible);
    }
    view->graph = spawn_model_graph_tree(world);
    view->realm = spawn_realm(world, local_game, view->seed);
    realm_generate_start(world, view->realm);
    zox_vox_gpu_budget_ms = 1000;       // its models meshed at once: the realm's hundreds go first
}

// its skeleton's mesh built and only its camera's to draw
static byte trees_view_body_ready(ecs* world, entity body) {
    const entity skeleton = zox_get_link(world, body, SkeletonLink);
    const entity mesh = zox_valid(skeleton) ? zox_get_link(world, skeleton, ActiveMesh) : 0;
    if (!zox_valid(mesh)) {
        return 0;
    }
    if (!zox_get_link(world, mesh, CameraRenderer)) {
        zox_link(world, mesh, CameraRenderer, zox_get_link(world, body, CameraRenderer));
        zox_log("[trees] seed swaying on [%i] bones", zox_get(skeleton, BoneLinks)->length);
    }
    return 1;
}

// its stages: the app ready, a realm for their colours, the trees grown and meshed, then a page drawn and saved
static void trees_view_step(ecs* world, entity e, trees_view* view) {
    view->frames++;
    if (view->stage == 0) {
        if (zox_valid(main_app) && zox_has(main_app, ShadersReady) && zox_valid(local_game) && zox_valid(main_cameras[0]) &&
            zox_valid(zox_get_link(world, zox_players[0], MenuStart))) {
            trees_view_begin(world, view);
            trees_view_stage(view, 1);
        }
    } else if (view->stage == 1) {
        if (realm_generating(world, view->realm) || view->frames < trees_view_settle) {
            return;
        }
        for (int i = 0; i < view->count; i++) {
            const entity wood = trees_view_wood(world, view->realm, view->seeds[i]);
            const entity leaves = trees_view_leaves(world, view->realm, wood);
            if (!wood || !leaves) {
                zox_loge("[trees] realm [%i] has no wood and leaves", view->seed);
                engine_end();
                return;
            }
            view->models[i] = spawn_zoxel_tree_model(world, 0, view->graph, wood, leaves, view->seeds[i]);
        }
        trees_view_stage(view, 2);
    } else if (view->stage == 2) {
        for (int i = 0; i < view->count; i++) {
            if (!tree_mesh(world, view->models[i])) {
                return;
            }
        }
        zox_time_step = trees_sway_still;
        trees_view_page(world, view);
        trees_view_stage(view, 3);
    } else if (view->stage == 3) {
        const byte sways = view->page == trees_page_sway;
        if (sways && !trees_view_body_ready(world, view->body)) {
            view->frames = 0;
        } else if (view->frames == (view->frame ? trees_sway_drawn : trees_view_drawn)) {
            char name[16];
            snprintf(name, sizeof(name), sways ? "%s_%02i" : "%s", trees_page_names[view->page], view->frame);
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s/%s.bmp", view->out, name);
            trees_view_stage(view, 4);
        }
    } else if (view->stage == 4) {
        if (zox_screenshot_request[0]) {
            return;
        }
        if (view->page == trees_page_sway && ++view->frame < trees_sway_frames) {
            zox_time_step = trees_sway_apart;       // for one frame
            trees_view_stage(view, 5);
            return;
        }
        entity_array_d* drawn = zox_each_collect(world, zox_id(TreesViewPage));
        for (uint i = 0; i < drawn->size; i++) {
            zox_delete_safe(drawn->data[i]);
        }
        dispose_entity_array_d(drawn);
        if (view->page == trees_page_sway) {
            zox_remove(e, ViewTrees);
            engine_end();
            return;
        }
        view->page++;
        trees_view_stage(view, 2);
    } else {
        zox_time_step = trees_sway_still;
        trees_view_stage(view, 3);
    }
}

void trees_view_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(TreesView);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(TreesView, view);
        trees_view_step(world, e, &view->value);
    }
    zox_sys_on_end();
} zoxd_system(trees_view_system);

static void trees_view_launch(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        const entity e = zox_lookup(world, "trees_view");
        if (!launch_argument(world, it->entities[i], e, argv)) {
            continue;
        }
        trees_view view = { .seed = 1 };
        char seeds[64] = "";
        if (sscanf(argv[2], "%i:%63[0-9,]:%127[^\n]", &view.seed, seeds, view.out) != 3) {
            zox_loge("--trees expects <realm seed>:<tree seeds>:<folder>");
            continue;
        }
        for (const char* at = seeds; at && view.count < trees_view_most; at = strchr(at, ',')) {
            at += *at == ',';
            view.seeds[view.count++] = atoi(at);
        }
        zox_set(e, TreesView, { view });
        zox_add(e, ViewTrees);
    }
}

static void trees_view_register(ecs* world) {
    zox_system_1(
        trees_view_system,
        zoxp_dbg_end,
        [out] TreesView,
        [none] ViewTrees
    );
    const entity e = zox_new();
    zox_set_name(e, "trees_view");
    zox_add(e, TreesView);
    spawn_launch_arg(world, e, "--trees");
    zox_on_add(trees_view_launch, [none] args.ArgInvoke);
}
