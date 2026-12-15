// tst: glow_view, a glowing block (BlockGlow: glow stones) draws brighter than white (doc/plans/hdr.md): its faces'
//  colour alpha on the cpu (lights3 build_smooth), the draw's glows by voxel on the gpu (lights3 gpu_mesh)
//  - and its light is blocks' (its own tree, not the sky's), in its chunk's mesh colours' g (the sky's r)
//  - a chunk3 parent's top middle chunk (chunk3_parent.c): a glow stone (BlockGlow 85, 2x, as the game's) and a plain
//    block a voxel apart in the sky's air, both white (the fixture's one white tile)
//  - a camera of its own straight to the screen in front of them, the game's view hidden (views_setup)
//  - the glow stone's front face drawn brighter than the plain block's, each channel: unglowing they're the same
//  - on the clamp tonemap (as it was written for): the soft one, the default since 2026-11-28, compresses colours past
//    white
//  - run: bash bsh/tst.sh glow_view
extern char zox_screenshot_request[256];
byte zox_tst_gview_stage = 0;
int zox_tst_gview_frames = 0;

byte zox_tst_gview_block = 0;        // blocks' light over the glow stone
byte zox_tst_gview_mesh_block = 0;   // the most blocks' light in its chunk's mesh colours
byte zox_tst_gview_gpu = 0;          // gpu meshed: no cpu mesh colours to read
entity zox_tst_gview_camera = 0;
const byte3 zox_tst_gview_glow = { 6, 7, 5 };   // the glow stone, the plain block at zox_tst_gview_plain
const byte3 zox_tst_gview_plain = { 4, 7, 5 };

// a voxel's front face's middle (+z), the top middle chunk's local voxel, half a unit a voxel (the parent's 0.5)
static inline float3 zox_tst_gview_front(byte3 local) {
    const int size = octree_size(terrain_depth);
    return float3_add(voxel_to_real_position((int3) { local.x, size + local.y, local.z }, 0.5f, 0.5f),
        (float3) { 0, 0, 0.25f });
}

void zox_tst_glow_view_setup() {
    zox_tonemap = 0;
    zox_tst_views_setup();
}

byte zox_tst_glow_view_ready(ecs* world) {
    if (!zox_tst_chunk3_parent_ready(world)) {
        return 0;
    }
    const byte3 local = zox_tst_gview_glow;
    if (zox_tst_gview_stage == 0) {
        const byte glow = zox_tst_chunks_block(world, zox_block_material_solid, 230);
        const byte plain = zox_tst_chunks_block(world, zox_block_material_solid, 0);
        zox_tst_check(glow && plain, "the realm has no glow stone (solid, light 230) or plain block [%i %i]", glow, plain);
        VoxelNodeQueue* queue = zox_getm(zox_tst_chunk_at(world, (int3) { 0, 1, 0 }), VoxelNodeQueue);
        a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = glow, .position = local });
        a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = plain, .position = zox_tst_gview_plain });
        zox_tst_gview_stage = 1;
        return 0;
    }
    if (zox_tst_gview_stage == 1) {
        if (!zox_tst_views_app_ready(world)) {
            return 0;
        }
        // between the two, far enough back for both
        const float3 target = float3_scale(float3_add(zox_tst_gview_front(local), zox_tst_gview_front(zox_tst_gview_plain)), 0.5f);
        const float3 eye = float3_add(target, (float3) { 0, 0.2f, 1.4f });
        zox_tst_gview_camera = spawn_viewport_camera(world, main_app, eye, camera_look_at(eye, target), 60,
            viewport_grid_cell(0, 1, 1));
        zox_setv(zox_tst_gview_camera, Color, ((color) { 20, 20, 30, 255 }));
        zox_tst_views_only(world);
        zox_tst_gview_stage = 2;
        return 0;
    }
    if (zox_tst_gview_stage == 2) {
        const entity chunk = zox_tst_chunk_at(world, (int3) { 0, 1, 0 });
        const entity material = get_chunk_material(world, chunk, zox_block_material_solid);
        const entity mesh = zox_valid(material) ? zox_get_link(world, material, ActiveMesh) : 0;
        zox_tst_waiting = "the solid mesh to finish fading in";
        if (!zox_valid(mesh) || zox_has(mesh, Disabled) || zox_has(mesh, MeshFading) ||
            !mesh_index_count(world, mesh) || zox_tst_chunks_busy(world, zox_tst_chunks_parent))
        {
            return 0;
        }
        // its screen texture is made on its first pass, then the screenshot at the end of a frame it drew in
        zox_tst_waiting = "the view drawn twice";
        static uint passes = 0;
        if (!zox_tst_gview_frames++) {
            passes = zox_tst_camera_render_passes;
        }
        if (zox_tst_camera_render_passes < passes + 2) {
            return 0;
        }
        // its light in blocks' tree (not the sky's), and in its chunk's mesh colours' g (lights3/sys/build_smooth.c)
        const LightOctree* block = chunk_lights(world, chunk, zox_light_block);
        zox_tst_gview_block = block ? getv_LightOctree(block, zox_getv(chunk, NodeDepth), (byte3) { local.x, local.y + 1, local.z }) : 0;
        entity meshes[zox_chunk_meshes_max];
        const uint count = get_chunk_meshes(world, chunk, meshes);
        for (uint i = 0; i < count; i++) {
            if (zox_has(meshes[i], GpuMesh)) {
                // its lights in its gpu buffer (ColorsGPULink): each vertex the sky's corners, then blocks' (a byte each)
                zox_tst_gview_gpu = 1;
                const uint vertices = zox_has(meshes[i], MeshRenderCount) ? zox_getv(meshes[i], MeshRenderCount) / 6 * 4 : 0;
                const guint buffer = zox_has(meshes[i], ColorsGPULink) ? zox_getv(meshes[i], ColorsGPULink) : 0;
                uint* lights = vertices && buffer ? malloc(vertices * 2 * sizeof(uint)) : NULL;
                if (lights) {
                    zox_gpu_storage_read(buffer, 0, vertices * 2 * sizeof(uint), lights);
                    for (uint v = 0; v < vertices; v++) {
                        for (byte k = 0; k < 4; k++) {
                            const byte b = (lights[v * 2 + 1] >> (k * 8)) & 255;
                            if (b > zox_tst_gview_mesh_block) {
                                zox_tst_gview_mesh_block = b;
                            }
                        }
                    }
                    free(lights);
                }
                continue;
            }
            const MeshColors* colors = zox_has(meshes[i], MeshColors) ? zox_get(meshes[i], MeshColors) : NULL;
            for (int c = 0; colors && c < colors->length; c++) {
                if (colors->value[c].g > zox_tst_gview_mesh_block) {
                    zox_tst_gview_mesh_block = colors->value[c].g;
                }
            }
        }
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("glow_view.bmp"));
        zox_tst_gview_stage = 3;
        return 0;
    }
    zox_tst_waiting = "the screenshot";
    return !zox_screenshot_request[0];
}

// a face's middle's average colour in the screenshot, where a point lands in the test's view
static inline int3 zox_tst_gview_seen(ecs* world, const byte* image, int2 size, float3 point) {
    const float4 seen = camera_project_point(zox_getv(zox_tst_gview_camera, ViewProjectionMatrix), point);
    const int x = (int) ((seen.x + 1) * 0.5f * size.x);
    const int y = size.y - 1 - (int) ((seen.y + 1) * 0.5f * size.y);
    int3 sum = int3_zero;
    int count = 0;
    for (int i = -3; i <= 3; i++) for (int j = -3; j <= 3; j++) {
        if (x + i < 0 || y + j < 0 || x + i >= size.x || y + j >= size.y) {
            continue;
        }
        const byte* p = zox_tst_pixel(image, size, x + i, y + j);
        sum = (int3) { sum.x + p[0], sum.y + p[1], sum.z + p[2] };
        count++;
    }
    return count ? (int3) { sum.x / count, sum.y / count, sum.z / count } : int3_zero;
}

void zox_tst_glow_view_check(ecs* world) {
    int2 size;
    byte* image = zox_load_bmp(zox_tst_path("glow_view.bmp"), &size);
    zox_tst_check(image, "glow_view.bmp wasn't saved");
    if (!image) {
        return;
    }
    const int3 glow = zox_tst_gview_seen(world, image, size, zox_tst_gview_front(zox_tst_gview_glow));
    const int3 plain = zox_tst_gview_seen(world, image, size, zox_tst_gview_front(zox_tst_gview_plain));
    free(image);
    zox_log("[tst] glow_view: the glow stone's face [%i %i %i], the plain block's [%i %i %i], blocks' light over it [%i], in its mesh colours [%i]",
        glow.x, glow.y, glow.z, plain.x, plain.y, plain.z, zox_tst_gview_block, zox_tst_gview_mesh_block);
    zox_tst_check(zox_tst_gview_block > darklight, "blocks' light over the glow stone is [%i]: not in its own tree", zox_tst_gview_block);
    zox_tst_check(zox_tst_gview_mesh_block > darklight, "its chunk's mesh (colours' g, or gpu vertex lights) carry no blocks' light [%i] gpu [%i]",
        zox_tst_gview_mesh_block, zox_tst_gview_gpu);
    zox_tst_check(plain.x > 100, "the plain block isn't in view, or dark [%i %i %i]", plain.x, plain.y, plain.z);
    zox_tst_check(glow.x > plain.x + 16 && glow.y > plain.y + 16 && glow.z > plain.z + 16,
        "the glow stone [%i %i %i] isn't drawn brighter than the plain block [%i %i %i]", glow.x, glow.y, glow.z,
        plain.x, plain.y, plain.z);
}
