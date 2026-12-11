// tst: place_mesh_top, a block in the top chunk's highest voxel shows its upward face against missing land above
static entity zox_tst_ptop_chunk = 0;
static int zox_tst_ptop_stage = 0;
static int zox_tst_ptop_found = 0;
static int zox_tst_ptop_target = 0;
static double zox_tst_ptop_time = 0;

static void zox_tst_ptop_face(ecs* world, entity terrain, const zox_tst_mesh_face* face, void* data) {
    (void) world;
    (void) terrain;
    (void) data;
    int3 front, back;
    if (zox_tst_mesh_face_cells(face, &front, &back) == 1 && front.y == zox_tst_ptop_target + 1 && back.y == zox_tst_ptop_target) {
        zox_tst_ptop_found = 1;
    }
}

byte zox_tst_place_mesh_top_ready(ecs* world) {
    if (!zox_tst_air_chunk(world)) {
        return 0;
    }
    const entity terrain = zox_tst_world_terrain;
    const int length = octree_size(zox_getv(terrain, NodeDepth));
    if (zox_tst_ptop_stage == 0) {
        const entity chunk = int3_hashmap_get(zox_get(terrain, ChunkLinks)->value, (int3) { 0, render_distance_y, 0 });
        if (!zox_valid(chunk) || !zox_has(chunk, VoxelNodeQueue) || zox_getv(chunk, NodeDepth) != zox_getv(terrain, NodeDepth) ||
            (zox_has(chunk, GenerateChunk) && zox_getv(chunk, GenerateChunk))) {
            return 0;
        }
        zox_tst_ptop_chunk = chunk;
        const entity bricks = zox_tst_air_block(world, zox_id(BlockBricks));
        a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = zox_getv(bricks, BlockIndex),
            .position = { length / 2, length - 1, length / 2 } });
        zox_tst_ptop_target = render_distance_y * length + length - 1;
        zox_tst_ptop_stage = 1;
        zox_tst_ptop_time = zox_current_time;
        return 0;
    }
    // its upward face meshed, a 15s cap for the check to say it isn't
    zox_tst_waiting = "the top block's upward mesh face";
    int shown;
    const int vertices = zox_tst_pmesh_vertices(world, zox_tst_ptop_chunk, &shown);
    if (shown && vertices >= 24 && !zox_has(zox_tst_ptop_chunk, ChunkUpdate)) {
        zox_tst_ptop_found = 0;
        zox_tst_chunk_mesh_faces(world, zox_tst_world_terrain, zox_tst_ptop_chunk, zox_tst_ptop_face, NULL);
        if (zox_tst_ptop_found) {
            return 1;
        }
    }
    return zox_current_time - zox_tst_ptop_time > 15;
}

void zox_tst_place_mesh_top_check(ecs* world) {
    int shown = 0;
    const int vertices = zox_valid(zox_tst_ptop_chunk) ? zox_tst_pmesh_vertices(world, zox_tst_ptop_chunk, &shown) : 0;
    zox_tst_check(shown && vertices >= 24, "the top block has no shown full cube mesh");
    zox_tst_ptop_found = 0;
    zox_tst_chunk_mesh_faces(world, zox_tst_world_terrain, zox_tst_ptop_chunk, zox_tst_ptop_face, NULL);
    zox_tst_check(zox_tst_ptop_found, "no upward face at the world's top voxel [%i]", zox_tst_ptop_target);
}
