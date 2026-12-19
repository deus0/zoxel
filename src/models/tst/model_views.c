// tst: model_views, spawns a model and looks at it from 4 viewports
//  - its own model: a two coloured ball, 16 voxels across (spawn_vox_lods), no realm, player or terrain; the renderer
//      fixture in models' own build, the menus in the full app (lights/tst/chunk3_parent.c zox_tst_views_setup)
//  - for looking at a realm's model (a tool, bsh/tools/model.sh): zox_tst_model or zox_tst_seed set, it generates a realm of
//      its own on the main menu (the full app), then look at tst/model_views.bmp, or tst/models/<model name>.bmp (kept
//      per model, to compare them) (top left +z, top right +x, bottom left -z, bottom right above at an angle)
//  - zox_tst_model=<name> picks the model whose realm entity's name holds it, i.e. zox_tst_model=sword
//      (the realm's models are logged), else (empty) the first one
//  - zox_tst_seed=<seed>: its realm's seed (666 else), each realm's own models
//  - zox_tst_model_variant=<i>: its group's i-th model from the 4 sides, its full detail (an animation's frame: zox_tst_model="gravity cube on")
//  - zox_tst_model_variants=1: a model group's first 4 variants side by side, each from the same angle (chooks)
//  - the 4 cameras draw straight to the screen on gray, each filtered (CameraFilter) to its own copy
//      of the model (CameraRenderer), so no sky; the menu's view is hidden (nohud and its render texture)
//  - checks: a screenshot before the model spawns and one after differ in the middle of every viewport
//      (fails if a viewport's camera didn't draw it, or one camera's clear wiped the others)
//  - render code it leans on: spawn_viewport_camera, camera_look_at, viewport_grid_cell, zox_gpu_clear_rect
// tst: instance_views, the same views of the model drawn instanced (vox_instance_render_system, its own shader:
//  slimes and characters), tst/instance_views.bmp; both compared across backends by bsh/tools/compare_backends.sh
extern char zox_screenshot_request[256];
#define zox_tst_model_views_max 8
static int zox_tst_model_views_count = 4;
static entity zox_tst_model_views_comparison[zox_tst_model_views_max];

void zox_tst_model_views_compare(const entity* models, int count) {
    if (count >= 4 && count <= zox_tst_model_views_max && count % 2 == 0) {
        memcpy(zox_tst_model_views_comparison, models, count * sizeof(entity));
        zox_tst_model_views_count = count;
    }
}
const char* zox_tst_model_views_empty_file = "model_views_empty.bmp";
const char* zox_tst_model_views_file = "model_views.bmp";
byte zox_tst_model_views_instanced = 0;     // instance_views: each view's copy an instance renderer of the mesh
char zox_tst_model_views_model_file[192] = "";    // models/<name>.bmp, a copy kept per model
const char* zox_tst_model_views_names[zox_tst_model_views_max] = { "+z", "+x", "-z", "above", "5", "6", "7", "8" };
byte zox_tst_model_views_stage = 0;
int zox_tst_model_views_frames = 0;
entity zox_tst_model_views_cameras[zox_tst_model_views_max];
entity zox_tst_model_views_source = 0;     // the realm entity holding the model
entity zox_tst_model_views_model = 0;      // a model a test gives (slime_view), looked at instead of the realm's
entity zox_tst_model_views_mesh = 0;       // its model's mesh
entity zox_tst_model_views_meshes[zox_tst_model_views_max];  // each view's mesh (variants: a variant each)
entity zox_tst_model_views_clones[zox_tst_model_views_max];  // a copy of it for each view
entity zox_tst_model_views_realm = 0;
int zox_tst_model_views_models = 0;        // model meshes found last frame
int zox_tst_model_views_settled = 0;       // frames that count stayed the same
const float3 zox_tst_model_views_spot = { 0, 0, 0 };  // where it goes
const color zox_tst_model_views_background = { 96, 96, 96, 255 };

// the test's own model: a ball 16 voxels across, a red core in a yellow band (palette 1 and 2), all solid
entity zox_tst_model_views_spawn_own(ecs* world) {
    const byte depth = 4;
    const int length = octree_size(depth);
    ModelLods lods = { 0 };
    const entity model = spawn_vox_lods(world, 0, "model_views", depth, &lods);
    VoxelNode* voxels = zox_getm(model, VoxelNode);
    const float c = (length - 1) * 0.5f;
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        const float d = sqrtf((x - c) * (x - c) + (y - c) * (y - c) + (z - c) * (z - c));
        set_VoxelNode(voxels, depth, (byte3) { x, y, z }, d <= 4.5f ? 1 : (d <= 7.5f ? 2 : 0));
    }
    optimize_reduce_VoxelNode(voxels);
    ColorRGBs colors = { 0 };
    resize_ColorRGBs(&colors, 2);
    colors.value[0] = (color_rgb) { 200, 60, 60 };
    colors.value[1] = (color_rgb) { 230, 200, 70 };
    zox_set_ptr(model, ColorRGBs, colors);
    dispose_ColorRGBs(&colors);
    // its lods built from those voxels (as set_vox_lods_materials does)
    for (byte d = 0; d <= depth; d++) {
        zox_add(lods.value[d], BuildMesh);
    }
    return model;
}

// a realm child's model mesh (a model group, a model, or something linking one), if it has one ready to copy
entity zox_tst_model_views_mesh_of(ecs* world, entity e) {
    const entity model = zox_has(e, ModelLink) ? zox_get_link(world, e, ModelLink) : e;
    const entity first = get_model_first(world, model);
    if (!zox_valid(first) || !zox_has(first, MaxRenderDepth) || !zox_has(first, VoxLods)) {
        return 0;
    }
    const entity mesh = get_max_model_mesh(world, model);
    if (!zox_valid(mesh) || !zox_has(mesh, Mesh) || !mesh_index_count(world, mesh)) {
        return 0;
    }
    return mesh;
}

// a model's file: models/<its entity name without the _<id> on the end>.bmp
void zox_tst_model_views_file_name(const char* name, char* out, size_t out_size) {
    char base[128];
    snprintf(base, sizeof(base), "%s", name);
    char* underscore = strrchr(base, '_');
    // unnamed_<n> keeps its number, it's how they're told apart
    if (underscore && underscore[1] && strncmp(base, "unnamed_", 8) != 0) {
        byte digits = 1;
        for (const char* c = underscore + 1; *c; c++) {
            digits &= *c >= '0' && *c <= '9';
        }
        if (digits) {
            *underscore = 0;
        }
    }
    snprintf(out, out_size, "%s.bmp", base);
}


// whether the realm has a model mesh named with it yet
byte zox_tst_model_views_has(ecs* world, entity realm, const char* wanted) {
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int j = 0; j < it.count; j++) {
            const entity child = it.entities[j];
            const char* name = zox_getn(child);
            if (name && strstr(name, wanted) && zox_tst_model_views_mesh_of(world, child)) {
                return 1;
            }
        }
    }
    return 0;
}

// picks the realm's model to look at, logs the choices
entity zox_tst_model_views_pick(ecs* world, entity realm, int* models_count, byte log) {
    const char* wanted = getenv("zox_tst_model");
    entity first = 0;
    entity picked = 0;
    int count = 0;
    char names[1024] = "";
    char first_name[128] = "";
    char picked_name[128] = "";
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int j = 0; j < it.count; j++) {
            const entity child = it.entities[j];
            if (!zox_tst_model_views_mesh_of(world, child)) {
                continue;
            }
            // unnamed ones (vox files) by their place, so zox_tst_model=unnamed_17 picks one
            char unnamed[32];
            const char* name = zox_getn(child);
            if (!name || !name[0]) {
                snprintf(unnamed, sizeof(unnamed), "unnamed_%i", count);
                name = unnamed;
            }
            count++;
            if (strlen(names) + strlen(name) + 3 < sizeof(names)) {
                strcat(names, " ");
                strcat(names, name);
            }
            if (!first) {
                first = child;
                snprintf(first_name, sizeof(first_name), "%s", name);
            }
            if (!picked && wanted && wanted[0] && strstr(name, wanted)) {
                picked = child;
                snprintf(picked_name, sizeof(picked_name), "%s", name);
            }
        }
    }
    *models_count = count;
    if (!count || !log) {
        return 0;
    }
    zox_log("[tst] realm models [%i]:%s", count, names);
    if (wanted && wanted[0] && !picked) {
        zox_logw("[tst] no realm model named [%s], looking at the first", wanted);
    }
    zox_tst_model_views_file_name(picked ? picked_name : first_name,
        zox_tst_model_views_model_file, sizeof(zox_tst_model_views_model_file));
    return picked ? picked : first;
}

// each view's mesh: the model's, or with zox_tst_model_variants a variant each (the group's models, in turn)
void zox_tst_model_views_pick_meshes(ecs* world, entity source) {
    const char* variants = getenv("zox_tst_model_variants");
    const char* variant = getenv("zox_tst_model_variant");
    entity models[64] = { 0 };
    uint count = 0;
    const entity group = zox_has(source, ModelLink) ? zox_get_link(world, source, ModelLink) : source;
    if (variants && variants[0] == '1' && zox_valid(group) && zox_has(group, ModelGroup)) {
        count = zox_get_children_by_id(world, group, models, zox_tst_model_views_count, zox_id(Model));
    } else if (variant && zox_valid(group) && zox_has(group, ModelGroup)) {
        // one of the group's models (a VoxAnimation's frame) from all 4 sides
        const uint all = zox_get_children_by_id(world, group, models, 64, zox_id(Model));
        if (all) {
            models[0] = models[atoi(variant) % all];
            count = 1;
        }
    }
    for (int i = 0; i < zox_tst_model_views_count; i++) {
        // its most detailed mesh, as an npc up close (get_max_model_mesh stops at block_depth, an icon's)
        const entity model = count ? models[i % count] : 0;
        const entity mesh = model ? get_lodded_model(world, model, zox_getv(model, MaxRenderDepth)) : 0;
        const byte built = mesh_index_count(world, mesh) > 0;
        zox_tst_model_views_meshes[i] = built ? mesh : zox_tst_model_views_mesh;
    }
    if (count) {
        zox_log("[tst] looking at [%i] variants of [%s]", count, zox_getn(group));
    }
}

// the middle and size of a mesh, from its vertices
void zox_tst_model_views_bounds(ecs* world, entity mesh, float3* centre, float* radius) {
    const MeshVertices* vertices = zox_get(mesh, MeshVertices);
    float3 lower = vertices->value[0];
    float3 upper = vertices->value[0];
    for (int i = 1; i < vertices->length; i++) {
        const float3 v = vertices->value[i];
        lower = (float3) { fminf(lower.x, v.x), fminf(lower.y, v.y), fminf(lower.z, v.z) };
        upper = (float3) { fmaxf(upper.x, v.x), fmaxf(upper.y, v.y), fmaxf(upper.z, v.z) };
    }
    *centre = float3_scale(float3_add(lower, upper), 0.5f);
    *radius = float3_length(float3_subtract(upper, lower)) * 0.5f;
    if (*radius < 0.01f) {
        *radius = 0.01f;
    }
}


void zox_tst_model_views_screenshot(const char* path) {
    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", path);
}

uint zox_tst_model_views_passes = 0;    // camera passes when a view changed: shot after two more (as hdr's tests)

byte zox_tst_model_views_ready(ecs* world) {
    zox_tst_model_views_frames++;
    zox_tst_progress(zox_tst_model_views_stage * 10000 + zox_tst_model_views_frames);
    if (zox_tst_model_views_stage == 0) {
        if (!zox_tst_views_app_ready(world)) {
            return 0;
        }
        const char* seed_text = getenv("zox_tst_seed");    // a realm's seed to look at its own (a gravity cube's)
        if (zox_tst_model_views_comparison[0]) {
            zox_tst_model_views_model = zox_tst_model_views_comparison[0];
        } else if (!zox_tst_model_views_model && (getenv("zox_tst_model") || (seed_text && seed_text[0]))) {
            // a realm of its own, generated on the main menu (no game, no terrain)
            zox_tst_waiting = "the game to spawn a realm into";
            if (!zox_valid(local_game)) {
                return 0;
            }
            zox_tst_model_views_realm = spawn_realm(world, local_game, seed_text ? strtoul(seed_text, NULL, 10) : 666);
            zox_setv(zox_tst_model_views_realm, GenerateRealm, zox_generate_realm_start);
        } else if (!zox_tst_model_views_model) {
            zox_tst_model_views_model = zox_tst_model_views_spawn_own(world);
        }
        zox_tst_model_views_stage = 1;
        zox_tst_model_views_frames = 0;
        return 0;
    }
    // pick a model and place the cameras around it
    if (zox_tst_model_views_stage == 1) {
        zox_tst_waiting = "the realm to generate, and its models' meshes";
        // generated (GenerateRealm counts back to 0), then no new model meshes for a while
        if (zox_tst_model_views_realm && zox_getv(zox_tst_model_views_realm, GenerateRealm)) {
            return 0;
        }
        int count = 0;
        if (zox_tst_model_views_model) {
            // a test's own model: once its mesh is built
            zox_tst_waiting = "the test's model's mesh";
            if (!zox_tst_model_views_mesh_of(world, zox_tst_model_views_model)) {
                return 0;
            }
        } else {
            zox_tst_model_views_pick(world, zox_tst_model_views_realm, &count, 0);
            if (count != zox_tst_model_views_models) {
                zox_tst_model_views_models = count;
                zox_tst_model_views_settled = 0;
                return 0;
            }
            if (!count || ++zox_tst_model_views_settled < 30) {
                return 0;
            }
            // a model asked for by name may finish later than the rest (clothes), wait for it a while
            const char* wanted = getenv("zox_tst_model");
            if (wanted && wanted[0] && !zox_tst_model_views_has(world, zox_tst_model_views_realm, wanted) &&
                zox_tst_model_views_settled < 600) {
                zox_tst_waiting = "the model asked for by zox_tst_model";
                return 0;
            }
        }
        zox_tst_model_views_source = zox_tst_model_views_model ? zox_tst_model_views_model :
            zox_tst_model_views_pick(world, zox_tst_model_views_realm, &count, 1);
        zox_tst_model_views_mesh = zox_tst_model_views_mesh_of(world, zox_tst_model_views_source);
        zox_tst_model_views_pick_meshes(world, zox_tst_model_views_source);
        if (zox_tst_model_views_comparison[0]) {
            for (int i = 0; i < zox_tst_model_views_count; i++) {
                const entity model = get_model_first(world, zox_tst_model_views_comparison[i]);
                const entity mesh = get_lodded_model(world, model, zox_getv(model, MaxRenderDepth));
                if (!mesh_index_count(world, mesh)) {
                    return 0;
                }
                zox_tst_model_views_meshes[i] = mesh;
            }
        }
        const byte variants = zox_tst_model_views_meshes[1] != zox_tst_model_views_meshes[0];   // variants side by side
        const float3 spot = zox_tst_model_views_spot;
        float3 centre;
        float radius;
        zox_tst_model_views_bounds(world, zox_tst_model_views_mesh, &centre, &radius);
        float3 target = float3_add(spot, centre);
        if (variants) {
            radius *= 1.4f;     // the others can be bigger than the first
        }
        const float fov = 50;
        // far enough that its bounding sphere fits the view, with a margin
        float distance = radius / sinf(fov * 0.5f * degreesToRadians) * 1.15f;
        const char* angle = getenv("zox_tst_model_compare_angle");
        const float3 comparison_direction = angle && !strcmp(angle, "front") ? (float3) { 0, 0.2f, 1 } :
            (float3) { 1.6f, 0.75f, 0.85f };
        const float3 directions[zox_tst_model_views_max] = {
            { 0, 0.25f, 1 },
            { 1, 0.25f, 0 },
            { 0, 0.25f, -1 },
            { 0.6f, 1, 0.6f } };
        for (int i = 0; i < zox_tst_model_views_count; i++) {
            if (zox_tst_model_views_comparison[0]) {
                zox_tst_model_views_bounds(world, zox_tst_model_views_meshes[i], &centre, &radius);
                target = float3_add(spot, centre);
                distance = radius / sinf(fov * 0.5f * degreesToRadians) * (zox_tst_model_views_count == 8 ? 1.65f : 1.4f);
            }
            const float3 direction = zox_tst_model_views_comparison[0] ? comparison_direction :
                (variants ? (float3) { 0.8f, 0.45f, 1 } : directions[i]);
            const float3 position = float3_add(target, float3_scale(float3_normalize(direction), distance));
            const entity camera = spawn_viewport_camera(
                world,
                main_app,
                position,
                camera_look_at(position, target),
                fov,
                viewport_grid_cell(i, zox_tst_model_views_count / 2, 2));
            // draws only what's linked to it (its copy of the model) on gray: no sky, menu or terrain
            zox_add(camera, CameraFilter);
            zox_setv(camera, Color, zox_tst_model_views_background);
            zox_tst_model_views_cameras[i] = camera;
        }
        // only the 4 views on the screen: no hud, no menu's view
        zox_tst_views_only(world);
        zox_log("[tst] looking at [%s] mesh [%s] radius [%.2f] from [%.2f] away",
            zox_getn(zox_tst_model_views_source), zox_getn(zox_tst_model_views_mesh), radius, distance);
        zox_tst_model_views_stage = 2;
        zox_tst_model_views_frames = 0;
        return 0;
    }
    // the empty views, to compare with
    if (zox_tst_model_views_stage == 2) {
        zox_tst_waiting = "the empty views drawn twice, then their screenshot";
        static byte empty_shot = 0;
        if (zox_tst_model_views_frames == 1) {
            zox_tst_model_views_passes = zox_tst_camera_render_passes;
        }
        if (!empty_shot) {
            if (zox_tst_camera_render_passes < zox_tst_model_views_passes + 2) {
                return 0;
            }
            zox_tst_model_views_screenshot(zox_tst_path(zox_tst_model_views_empty_file));
            empty_shot = 1;
            return 0;
        }
        if (zox_screenshot_request[0]) {
            return 0;
        }
        // a copy of the model for each view, filtered to its camera
        for (int i = 0; i < zox_tst_model_views_count; i++) {
            entity clone;
            if (zox_tst_model_views_instanced) {
                clone = zox_ins(world, prefab_renderer_instance);
                zox_set_link(world, clone, InstanceLink, zox_tst_model_views_meshes[i]);
            } else {
                clone = spawn_mesh3_clone(world, zox_tst_model_views_meshes[i]);
                if (!clone) {
                    zox_tst_check(0, "couldn't copy the mesh of [%s]", zox_getn(zox_tst_model_views_source));
                    return 1;
                }
                zox_add(clone, VoxMesh);
            }
            zox_set_unique_name(clone, "model_views_model");
            zox_setv(clone, Position3D, zox_tst_model_views_spot);
            zox_setv(clone, Rotation3D, quaternion_identity);
            zox_setv(clone, Scale1, 1);
            zox_link(world, clone, CameraRenderer, zox_tst_model_views_cameras[i]);
            zox_tst_model_views_clones[i] = clone;
        }
        zox_tst_model_views_stage = 3;
        zox_tst_model_views_frames = 0;
        zox_tst_model_views_passes = zox_tst_camera_render_passes;
        return 0;
    }
    zox_tst_waiting = "the model views' clones uploaded and drawn twice, then their screenshot";
    if (zox_tst_model_views_stage == 3) {
        for (int i = 0; i < zox_tst_model_views_count; i++) {
            const entity clone = zox_tst_model_views_clones[i];
            if (zox_has(clone, MeshGPULink) && !zox_getv(clone, MeshGPULink).x) {
                zox_tst_model_views_passes = zox_tst_camera_render_passes;
                return 0;
            }
        }
        if (zox_tst_camera_render_passes < zox_tst_model_views_passes + 2) {
            return 0;
        }
        zox_tst_model_views_screenshot(zox_tst_path(zox_tst_model_views_file));
        zox_tst_model_views_stage = 4;
        return 0;
    }
    // saved at the end of the frame it was requested in
    return !zox_screenshot_request[0];
}

void zox_tst_model_views_check(ecs* world) {
    for (int i = 0; i < zox_tst_model_views_count; i++) {
        zox_tst_check(zox_valid(zox_tst_model_views_clones[i]), "view [%s]'s model wasn't spawned", zox_tst_model_views_names[i]);
        const entity camera = zox_tst_model_views_cameras[i];
        zox_tst_check(zox_valid(camera) && zox_is_linked(world, main_app, ViewportCamera, camera),
            "view [%s]'s camera isn't a viewport of the app", zox_tst_model_views_names[i]);
    }
    int2 size_empty;
    int2 size;
    byte* empty = zox_load_bmp(zox_tst_path(zox_tst_model_views_empty_file), &size_empty);
    byte* pixels = zox_load_bmp(zox_tst_path(zox_tst_model_views_file), &size);
    zox_tst_check(empty, "no empty views screenshot [%s]", zox_tst_path(zox_tst_model_views_empty_file));
    zox_tst_check(pixels, "no model views screenshot [%s]", zox_tst_path(zox_tst_model_views_file));
    // a realm model's kept by its name too
    if (pixels && !zox_tst_model_views_instanced && zox_tst_model_views_model_file[0]) {
        const byte copied = zox_copy_file(
            zox_tst_path(zox_tst_model_views_file),
            zox_tst_path(zox_tst_model_views_model_file));
        zox_tst_check(copied, "couldn't save [%s]", zox_tst_path(zox_tst_model_views_model_file));
        if (copied) {
            zox_log("[tst] saved [tst/%s]", zox_tst_model_views_model_file);
        }
    }
    if (empty && pixels && int2_equals(size, size_empty)) {
        // the middle half of each view: the model shows there, so pixels changed when it spawned
        //  (the screenshot's rows start at the top, as does viewport_grid_cell's index 0)
        const int columns = zox_tst_model_views_count / 2;
        const int2 half = { size.x / columns, size.y / 2 };
        for (int i = 0; i < zox_tst_model_views_count; i++) {
            const int2 corner = { (i % columns) * half.x, (i / columns) * half.y };
            int changed = 0;
            int total = 0;
            for (int y = corner.y + half.y / 4; y < corner.y + half.y * 3 / 4; y++) {
                for (int x = corner.x + half.x / 4; x < corner.x + half.x * 3 / 4; x++) {
                    const size_t p = ((size_t) y * size.x + x) * 3;
                    const int difference = abs(pixels[p] - empty[p]) + abs(pixels[p + 1] - empty[p + 1]) + abs(pixels[p + 2] - empty[p + 2]);
                    changed += difference > 24;
                    total++;
                }
            }
            const float share = total ? changed / (float) total : 0;
            zox_log("[tst] view [%s]: [%.1f%%] of its middle changed with the model", zox_tst_model_views_names[i], share * 100);
            zox_tst_check(share > 0.02f, "view [%s] didn't draw the model, [%.2f%%] of its middle changed",
                zox_tst_model_views_names[i], share * 100);
        }
    } else if (empty && pixels) {
        zox_tst_check(0, "screenshots differ in size [%ix%i] and [%ix%i]", size_empty.x, size_empty.y, size.x, size.y);
    }
    free(empty);
    free(pixels);
}

byte zox_tst_instance_views_ready(ecs* world) {
    zox_tst_model_views_instanced = 1;
    zox_tst_model_views_empty_file = "instance_views_empty.bmp";
    zox_tst_model_views_file = "instance_views.bmp";
    return zox_tst_model_views_ready(world);
}
