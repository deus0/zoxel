// tst: furniture_place, a bed and a door placed in the world are bigger than a block (doc/plans/multi_block_vox.md)
//  - places grass, a bed, a door and a street lamp 4 voxels apart in the all-air chunk fixture (no player), the same
//    block-vox spawn path as a placed world block
//  - each spawns one block vox at its voxel, in the middle of its cube (one block, the bed's and door's two a side,
//      the lamp's four); its mesh in the world (its transform) sits on its block's bottom, inside its cube, the bed and
//      door two blocks long or tall from the base voxel's corner, at a block's detail (their render depth a depth past
//      the chunk's), the lamp three tall
//  - at Block Res 5 and 6 too (their models a depth finer, vox_model_scale voxels: the meshes twice the size; the
//      lamp's capped at the lods' last, its voxels bigger: it drew half its size)
//  - each spawned hidden, faded in (MeshFade 1 to 0, rendering/sys/mesh_fade.c)
//  - run: bash bsh/tst.sh furniture_place (furniture_place_res5, furniture_place_res6)
#define zox_tst_fplace_count 4
const char* zox_tst_fplace_names[zox_tst_fplace_count] = { "grass", "bed", "door", "street lamp" };
byte zox_tst_fplace_stage = 0;
float zox_tst_fplace_first_fade = -1;
entity zox_tst_fplace_chunk = 0;
byte3 zox_tst_fplace_at;

static inline entity zox_tst_fplace_vode(ecs* world, entity chunk, byte3 position) {
    const VoxelNode* node = get_VoxelNode(zox_get(chunk, VoxelNode), zox_getv(chunk, NodeDepth), position);
    return node && is_linked_VoxelNode(node) ? get_entity_VoxelNode(node) : 0;
}

// the realm's first block with a tag (biome blocks aren't the realm's children, they're in its BlockLinks)
static inline entity zox_tst_fplace_block(ecs* world, entity realm, entity tag) {
    const BlockLinks* blocks = zox_get(realm, BlockLinks);
    for (int i = 0; i < blocks->length; i++) {
        if (zox_valid(blocks->value[i]) && ecs_has_id(world, blocks->value[i], tag)) {
            return blocks->value[i];
        }
    }
    return 0;
}

byte zox_tst_furniture_place_ready(ecs* world) {
    const entity chunk = zox_tst_air_chunk(world);
    if (!chunk) {
        return 0;
    }
    const entity realm = zox_tst_world_realm;
    zox_tst_progress(zox_tst_fplace_stage);
    if (zox_tst_fplace_stage == 0) {
        zox_tst_waiting = "four blocks placed in the all-air chunk";
        zox_tst_fplace_at = (byte3) { 2, 6, 8 };
        VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
        const entity tags[zox_tst_fplace_count] = { zox_id(BlockFlower), zox_id(BlockBed), zox_id(BlockDoor), zox_id(BlockLamp) };
        entity blocks[zox_tst_fplace_count];
        for (byte i = 0; i < zox_tst_fplace_count; i++) {
            blocks[i] = zox_tst_fplace_block(world, realm, tags[i]);
            zox_tst_check(zox_valid(blocks[i]), "the realm has no %s block", zox_tst_fplace_names[i]);
            if (!zox_valid(blocks[i])) {
                return 1;
            }
            // the one block model grass, as the game's (gam/zoxel/blocks/ins/grass.c)
            if (!i) {
                zox_set_link(world, blocks[i], ModelLink, spawn_model_grass(world, 666, block_model_depth(), color_green));
            }
            a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = zox_getv(blocks[i], BlockIndex), .position = { 2 + i * 4, 6, 8 } });
        }
        zox_tst_fplace_chunk = chunk;
        zox_tst_fplace_stage = 1;
        mesh_fade_time = 1000;  // held hidden till all are seen
        return 0;
    }
    zox_tst_waiting = "the blocks' block voxes and their meshes, faded in";
    byte fading = 0;
    for (byte i = 0; i < zox_tst_fplace_count; i++) {
        const byte3 at = { zox_tst_fplace_at.x + i * 4, zox_tst_fplace_at.y, zox_tst_fplace_at.z };
        const entity vode = zox_tst_fplace_vode(world, chunk, at);
        // spawned hidden, faded in (MeshFade): the grass's when first seen
        if (!i && zox_valid(vode) && zox_tst_fplace_first_fade < 0) {
            zox_tst_fplace_first_fade = zox_getv(vode, MeshFade);
        }
        const entity mesh = zox_valid(vode) ? zox_get_link(world, vode, InstanceLink) : 0;
        if (!zox_valid(mesh) || !zox_has(mesh, MeshVertices) || !zox_get(mesh, MeshVertices)->length) {
            return 0;
        }
        fading |= zox_has(vode, MeshFading);
    }
    mesh_fade_time = 0.4f;
    if (fading) {
        return 0;
    }
    zox_tst_fplace_stage = 2;
    return 1;
}

void zox_tst_furniture_place_check(ecs* world) {
    zox_tst_check(zox_tst_fplace_stage == 2, "the grass, bed, door and lamp never all had a block vox with a mesh");
    if (zox_tst_fplace_stage != 2) {
        return;
    }
    zox_tst_check(zox_tst_fplace_first_fade > 0.5f, "the grass was first seen at fade [%.2f], not hidden (near 1)",
        zox_tst_fplace_first_fade);
    const float block = zox_getv(zox_tst_world_terrain, BlockScale);
    const entity chunk = zox_tst_fplace_chunk;
    const int length = octree_size(zox_getv(chunk, NodeDepth));
    const int3 chunk_position = zox_getv(chunk, ChunkPosition);
    const char** names = zox_tst_fplace_names;
    for (byte i = 0; i < zox_tst_fplace_count; i++) {
        const byte3 at = { zox_tst_fplace_at.x + i * 4, zox_tst_fplace_at.y, zox_tst_fplace_at.z };
        const entity vode = zox_tst_fplace_vode(world, chunk, at);
        const entity mesh = zox_get_link(world, vode, InstanceLink);
        const MeshVertices* vertices = zox_get(mesh, MeshVertices);
        // its mesh in the world (its instance's transform), from its base voxel's low corner, in blocks
        const float4x4 matrix = zox_getv(vode, TransformMatrix);
        const float3 corner = {
            (chunk_position.x * length + at.x) * block,
            (chunk_position.y * length + at.y) * block,
            (chunk_position.z * length + at.z) * block };
        float3 min = float3_sub(float4x4_multiply_float3(matrix, vertices->value[0]), corner), max = min;
        for (int j = 1; j < vertices->length; j++) {
            const float3 v = float3_sub(float4x4_multiply_float3(matrix, vertices->value[j]), corner);
            min = (float3) { v.x < min.x ? v.x : min.x, v.y < min.y ? v.y : min.y, v.z < min.z ? v.z : min.z };
            max = (float3) { v.x > max.x ? v.x : max.x, v.y > max.y ? v.y : max.y, v.z > max.z ? v.z : max.z };
        }
        min = float3_scale(min, 1 / block);
        max = float3_scale(max, 1 / block);
        const float3 p = float3_scale(float3_sub(zox_getv(vode, Position3D), corner), 1 / block);
        const byte depth = zox_getv(vode, RenderDepth);
        zox_tst_check(zox_getv(vode, MeshFade) == 0, "the %s faded in to [%.2f], not drawn whole", names[i], zox_getv(vode, MeshFade));
        const entity model = zox_get_link(world, vode, ModelLink);
        zox_log("[tst] [metric] Block Res [%i] %s at [%.3f %.3f %.3f] blocks from its voxel's corner, scale [%.3f], render depth [%i] (model max [%i]), mesh [%.3f %.3f %.3f] to [%.3f %.3f %.3f] blocks",
            block_depth, names[i], p.x, p.y, p.z, zox_getv(vode, Scale1), depth, zox_valid(model) && zox_has(model, MaxRenderDepth) ?
            zox_getv(model, MaxRenderDepth) : -1, min.x, min.y, min.z, max.x, max.y, max.z);
        // at its model's cube's middle (one block, the bed's and door's two a side, the lamp's four), the cube's corner
        //  at its voxel's
        const float middle = i == 3 ? 2 : i ? 1 : 0.5f;
        zox_tst_check(fabsf(p.x - middle) < 0.01f && fabsf(p.y - middle) < 0.01f && fabsf(p.z - middle) < 0.01f,
            "the %s is at [%.3f %.3f %.3f] blocks from its voxel's corner, not its cube's middle [%.1f]", names[i],
            p.x, p.y, p.z, middle);
        // its blocks: one (grass), two along x (bed) or up (door), three up (lamp)
        const float3 cube = { i == 1 ? 2 : 1, i == 2 ? 2 : i == 3 ? 3 : 1, 1 };
        // its bottom on its block's, inside its cube
        zox_tst_check(fabsf(min.y) < 0.05f, "the %s's bottom is [%.2f] blocks off its block's", names[i], min.y);
        zox_tst_check(min.x > -0.01f && min.z > -0.01f && max.x < cube.x + 0.01f && max.y < cube.y + 0.01f && max.z < cube.z + 0.01f,
            "the %s's mesh [%.2f %.2f %.2f] to [%.2f %.2f %.2f] blocks is out of its cube [%.0f %.0f %.0f]", names[i],
            min.x, min.y, min.z, max.x, max.y, max.z, cube.x, cube.y, cube.z);
        if (i == 3) {
            // three blocks tall (its block box), not half (its model capped at the lods' last at Block Res 5 and 6)
            zox_tst_check(fabsf(max.y - 3) < 0.05f, "the street lamp is [%.2f] blocks tall, not 3", max.y);
        }
        if (!i || i == 3) {
            continue;
        }
        // two blocks long (bed) or tall (door) from its base voxel's corner
        const float long_axis = i == 1 ? max.x - min.x : max.y - min.y;
        zox_tst_check(fabsf(min.x) < 0.05f && fabsf(long_axis - 2) < 0.05f, "the %s starts at [%.2f] and is [%.2f] blocks long, not 0 and 2",
            names[i], min.x, long_axis);
        zox_tst_check(depth == zox_getv(zox_tst_fplace_vode(world, chunk, zox_tst_fplace_at), RenderDepth) + 1,
            "the %s's render depth is [%i], not a depth past a one block model's", names[i], depth);
    }
}

// Block Res 5 and 6 (VR's): block models a depth finer than a block's, the same size and place
void zox_tst_furniture_place_res5() {
    block_depth_set(local_world, 5);
}

void zox_tst_furniture_place_res6() {
    block_depth_set(local_world, block_depth_limits.y);
}

void zox_tsts_furniture(ecs* world) {
    zox_tst_add("furniture_place", zox_tst_furniture_place_ready, zox_tst_furniture_place_check, 60);
    zox_tst_set_setup("furniture_place", NULL, 1);
    zox_tst_add("furniture_place_res5", zox_tst_furniture_place_ready, zox_tst_furniture_place_check, 60);
    zox_tst_set_setup("furniture_place_res5", zox_tst_furniture_place_res5, 1);
    zox_tst_add("furniture_place_res6", zox_tst_furniture_place_ready, zox_tst_furniture_place_check, 60);
    zox_tst_set_setup("furniture_place_res6", zox_tst_furniture_place_res6, 1);
}
