// tst: face_view, the face view (render_face_view, view.glsl zox_face_view) on a stair block (block_graph_stairs)
//  - a camera of its own from the front and above, the block's corner at the origin, a voxel the grid's unit
//  - its high step's top the up colour (green), its low step's front the front colour (blue), 15 grid lines across
//    that front (16 voxels)
//  - tool face_views (no checks): a stair block and a flight of 4 from the side, tst/<dir>/face_views.bmp
//  - run: bash bsh/tst.sh face_view, bash bsh/tst.sh face_views
byte zox_tst_face_stage = 0;
byte zox_tst_face_tool = 0;     // the tool's side views, not the test's
uint zox_tst_face_passes = 0;
float zox_tst_face_side = 1;    // the block's side, metres
entity zox_tst_face_model = 0;
entity zox_tst_face_cameras[2];
entity zox_tst_face_last = 0;   // the last copy spawned: shot once it is on the gpu
const byte zox_tst_face_depth = 4;  // 16 voxels a side

// a camera looking at the block (or flight) at at from direction, its own view cell, drawing only what's linked to it
static entity zox_tst_face_camera(ecs* world, float3 at, float3 direction, byte cell) {
    const float3 eye = float3_add(at, float3_scale(float3_normalize(direction), zox_tst_face_side * (zox_tst_face_tool ? (cell ? 9 : 4) : 2.4f)));
    const entity camera = spawn_viewport_camera(world, main_app, eye, camera_look_at(eye, at), 50,
        viewport_grid_cell(cell, zox_tst_face_tool ? 2 : 1, 1));
    zox_add(camera, CameraFilter);
    zox_setv(camera, Color, ((color) { 96, 96, 96, 255 }));
    return camera;
}

// a copy of the stair mesh, its corner at offset blocks, drawn by camera
static void zox_tst_face_clone(ecs* world, entity mesh, float3 lower, float3 offset, entity camera) {
    const entity clone = spawn_mesh3_clone(world, mesh);
    zox_add(clone, VoxMesh);
    zox_setv(clone, Position3D, float3_subtract(float3_scale(offset, zox_tst_face_side), lower));
    zox_setv(clone, Rotation3D, quaternion_identity);
    zox_setv(clone, Scale1, 1);
    zox_link(world, clone, CameraRenderer, camera);
    zox_tst_face_last = clone;
}

// the test: one block from the front above; the tool: one block, and a flight of 4 rising to -z, from the side
static void zox_tst_face_spawn_views(ecs* world, entity mesh) {
    float3 centre;
    float radius;
    zox_tst_model_views_bounds(world, mesh, &centre, &radius);
    zox_tst_face_side = radius * 2 / sqrtf(3);
    const float half = zox_tst_face_side * 0.5f;
    const float3 lower = float3_subtract(centre, (float3) { half, half, half });
    render_face_view = 1;
    render_face_grid = zox_tst_face_side / octree_size(zox_tst_face_depth);
    const float3 middle = { half, half, half };
    if (!zox_tst_face_tool) {
        zox_tst_face_cameras[0] = zox_tst_face_camera(world, middle, (float3) { 0.25f, 0.8f, 1 }, 0);
        zox_tst_face_clone(world, mesh, lower, float3_zero, zox_tst_face_cameras[0]);
        return;
    }
    zox_tst_face_cameras[0] = zox_tst_face_camera(world, middle, (float3) { 1, 0.15f, 0 }, 0);
    zox_tst_face_clone(world, mesh, lower, float3_zero, zox_tst_face_cameras[0]);
    const float3 flight = { half, 2 * zox_tst_face_side, -zox_tst_face_side };
    zox_tst_face_cameras[1] = zox_tst_face_camera(world, flight, (float3) { 1, 0.15f, 0 }, 1);
    for (int i = 0; i < 4; i++) {
        zox_tst_face_clone(world, mesh, lower, (float3) { 0, i, -i }, zox_tst_face_cameras[1]);
    }
}

static const char* zox_tst_face_file() {
    return zox_tst_path(zox_tst_face_tool ? "face_views.bmp" : "face_view.bmp");
}

byte zox_tst_face_view_ready(ecs* world) {
    if (zox_tst_face_stage == 0) {
        if (!zox_tst_views_app_ready(world)) {
            return 0;
        }
        zox_tst_views_only(world);
        zox_tst_face_model = spawn_vox_lods(world, 0, "stairs", zox_tst_face_depth, NULL);
        set_block_vox_graph(world, zox_tst_face_model, block_graph_stairs);
        zox_tst_face_stage = 1;
        return 0;
    }
    if (zox_tst_face_stage == 1) {
        zox_tst_waiting = "the stair block's mesh";
        const entity mesh = zox_has(zox_tst_face_model, Generating) ? 0 :
            get_lodded_model(world, zox_tst_face_model, zox_tst_face_depth);
        if (!zox_valid(mesh) || zox_has(mesh, BuildMesh) || !mesh_index_count(world, mesh)) {
            return 0;
        }
        zox_tst_face_spawn_views(world, mesh);
        zox_tst_face_passes = zox_tst_camera_render_passes;
        zox_tst_face_stage = 2;
        return 0;
    }
    if (zox_tst_face_stage == 2) {
        zox_tst_waiting = "the copies uploaded, then the views drawn";
        if (!zox_getv(zox_tst_face_last, MeshGPULink).x) {
            zox_tst_face_passes = zox_tst_camera_render_passes;
            return 0;
        }
        if (zox_tst_camera_render_passes < zox_tst_face_passes + 3) {
            return 0;
        }
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_face_file());
        zox_tst_face_stage = 3;
        return 0;
    }
    zox_tst_waiting = "the screenshot";
    return !zox_screenshot_request[0];
}

// where a point on the block (in voxels) lands on the screenshot
static int2 zox_tst_face_seen(ecs* world, int2 size, float3 voxel) {
    const float3 point = float3_scale(voxel, render_face_grid);
    const float4 seen = camera_project_point(zox_getv(zox_tst_face_cameras[0], ViewProjectionMatrix), point);
    return (int2) { (int) ((seen.x + 1) * 0.5f * size.x), size.y - 1 - (int) ((seen.y + 1) * 0.5f * size.y) };
}

static const byte* zox_tst_face_pixel(ecs* world, const byte* image, int2 size, float3 voxel) {
    const int2 p = zox_tst_face_seen(world, size, voxel);
    return zox_tst_pixel(image, size, int_clamp(p.x, 0, size.x - 1), int_clamp(p.y, 0, size.y - 1));
}

// grid lines (dark runs) crossed from a voxel point to another, along the screen between them
static int zox_tst_face_lines(ecs* world, const byte* image, int2 size, float3 from, float3 to) {
    const int2 a = zox_tst_face_seen(world, size, from), b = zox_tst_face_seen(world, size, to);
    const int steps = int_max(abs(b.x - a.x), abs(b.y - a.y));
    int lines = 0;
    byte dark = 0;
    for (int i = 0; i <= steps; i++) {
        const int x = a.x + (b.x - a.x) * i / int_max(steps, 1), y = a.y + (b.y - a.y) * i / int_max(steps, 1);
        const byte* p = zox_tst_pixel(image, size, int_clamp(x, 0, size.x - 1), int_clamp(y, 0, size.y - 1));
        const byte now = p[2] < 170;    // the front's blue darkened by a line
        lines += now && !dark;
        dark = now;
    }
    return lines;
}

void zox_tst_face_view_check(ecs* world) {
    int2 size;
    byte* image = zox_load_bmp(zox_tst_face_file(), &size);
    zox_tst_check(image, "face_view.bmp wasn't saved");
    if (!image) {
        return;
    }
    const byte* top = zox_tst_face_pixel(world, image, size, (float3) { 8.5f, 16, 4.5f });
    const byte* front = zox_tst_face_pixel(world, image, size, (float3) { 8.5f, 3.5f, 16 });
    const int lines = zox_tst_face_lines(world, image, size, (float3) { 0.5f, 3.5f, 16 }, (float3) { 15.5f, 3.5f, 16 });
    zox_log("[tst] face_view: top [%i %i %i], front [%i %i %i], [%i] grid lines across the front", top[0], top[1],
        top[2], front[0], front[1], front[2], lines);
    zox_tst_check(top[1] > top[0] + 80 && top[1] > top[2] + 80, "the high step's top isn't the up colour (green)");
    zox_tst_check(front[2] > front[0] + 80 && front[2] > front[1] + 80, "the low step's front isn't the front colour (blue)");
    zox_tst_check(lines == 15, "[%i] grid lines across the front, not a voxel's apart (15)", lines);
    free(image);
}

void zox_tst_face_views_setup() {
    zox_tst_views_setup();
    zox_tonemap = 0;
    zox_tst_face_tool = 1;
    window_size_override = (int2) { 1200, 800 };
}

void zox_tst_face_view_setup() {
    zox_tst_views_setup();
    zox_tonemap = 0;
}
