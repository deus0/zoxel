// Our main spawn function
void spawned_block_vox(
    ecs* world,
    VoxelNode* octree,
    entity chunk,
    byte block_index,
    entity block,
    byte3 positionl,
    int3 positionv,
    float3 positionf,
    float scale,
    byte render_disabled,
    byte render_depth,
    float4 rotation)
{
    if (!zox_is_linked_any(world, block, BlockPrefabLink)) {
        return;
    }
    if (!octree) {
        zox_loge("null octree in [spawned_block_vox]")
        return;
    }
    // gett block data
    entity prefab = zox_get_link(world, block, BlockPrefabLink);
    entity vox =
        zox_get_link(world, block, ModelLink);
    entity e2;
    if (zox_has(prefab, BlockVox)) {
        e2 = spawn_block_vox(
            world,
            prefab,
            block,
            vox,
            block_index,
            render_depth,
            render_disabled,
            positionl,
            positionf,
            scale);
    } else if (zox_has(prefab, RendererInstance)) {
        e2 = spawn_block_vox_instanced(
            world,
            prefab,
            block,
            vox,
            block_index,
            render_depth,
            render_disabled,
            positionl,
            positionv,
            positionf,
            scale,
            rotation);
    } else if (zox_has(prefab, WorldBlock)) {
        zox_instance(prefab);
        e2 = e;
        zox_name("world_block");
        zox_setv(e2, BlockIndex, block_index);
        zox_setv(e2, VoxelLocalPosition, positionl);
        zox_setv(e2, Position3D, positionf);
        zox_setv(e2, BlockScale, scale);
    } else {
        return;
    }
    if (!e2) {
        // failed spawning
        return;
    }
    link_node_VoxelNode(octree, e2);
    // its model's frames played (vode_animate_system): a gravity cube's lights and rune
    if (zox_has(block, ModelAnimated)) {
        zox_add(e2, ModelAnimated);
    }
    // non fragmenting, like the chunk's meshes, ChildOf gave every chunk's block voxes their own tables
    zox_set_parent_non_fragment(world, e2, chunk);
    zox_set_link(world, e2, BlockLink, block);
    zox_set_link(world, e2, ChunkLink, chunk);
    // lit like the terrain around it, block_vox_lights_system keeps it updated
    if (zox_has(prefab, BlockVox) || zox_has(prefab, RendererInstance)) {
        set_block_vox_brightness(world, chunk, positionl, e2);
    }
    zox_add(e2, BlockSpawned);
    // spawn_line3(world, spawn_data.positionf, float3_add(spawn_data.positionf, (float3) { 0, 2, 0 }), 2, 3);
}

typedef struct {
    byte render_disabled;
    byte render_depth;
    float3 chunk_positionf;
    float chunk_scalev;
    float terrain_block_scale;
    entity_array_d* leaving;    // its block voxes still fading out, NULL if none
} UpdateBlockEntities;

// a chunk's block voxes streamed out and still fading out (vode_fade_out, sys/despawn.c), NULL if none
static inline entity_array_d* vodes_leaving(ecs* world, entity chunk) {
    entity_array_d* leaving = NULL;
    iter it = zox_children(world, chunk);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_has(e, MeshFadeOut) && zox_has(e, VoxelLocalPosition)) {
                if (!leaving) {
                    leaving = create_entity_array_d(initial_dynamic_array_size);
                }
                entity_array_d_add(leaving, e);
            }
        }
    }
    return leaving;
}

// one streamed back in before it faded out: linked to its voxel again, faded back in from where it was (no pop)
//  - one with under a frame's life left (destroy_in_time_system steps at most 0.1) is let go, a new one spawns
static inline byte vode_fade_back(ecs* world, const UpdateBlockEntities* data, VoxelNode* octree, entity block,
    byte3 position)
{
    for (size_t i = 0; i < data->leaving->size; i++) {
        const entity e = data->leaving->data[i];
        if (!zox_valid(e) || zox_get_link(world, e, BlockLink) != block ||
            !byte3_equals(zox_getv(e, VoxelLocalPosition), position) || zox_getv(e, DestroyInTime) <= 0.1)
        {
            continue;
        }
        data->leaving->data[i] = 0;
        link_node_VoxelNode(octree, e);
        zox_setv(e, DestroyInTime, 0);
        mesh_fade_in(world, e);
        zox_setv(e, Invisible, data->render_disabled);
        zox_setv(e, RenderDepth, block_model_render_depth(world, zox_get_link(world, e, ModelLink), data->render_depth));
        zox_setv(e, RenderDepthDirty, zox_dirty_trigger);
        return 1;
    }
    return 0;
}

void spawn_vodes_dive(
    ecs* world,
    const UpdateBlockEntities* data,
    entity chunk,
    byte blocks_length,
    const byte* is_vode,
    const entity* blocks,
    VoxelNode* octree,
    byte3 position,
    byte depth,
    byte max_depth,
    int3 chunk_block_position
) {
    if (!octree) {
        return;
    }
    // Dig more
    if (depth != max_depth) {
        depth++;
        position = byte3_mul1(position, 2);
        // int3_multiply_int_p(&position, 2);
        if (has_children_VoxelNode(octree)) {
            VoxelNode* kids = get_children_VoxelNode(octree);
            for (byte i = 0; i < octree_length; i++) {
                byte3 child_position = byte3_add(position, octree_positions[i]);
                spawn_vodes_dive(
                    world,
                    data,
                    chunk,
                    blocks_length,
                    is_vode,
                    blocks,
                    &kids[i],
                    child_position,
                    depth,
                    max_depth,
                    chunk_block_position
                );
            }
        }
        return;
    }
    // air returns!
    if (!octree->value) {
        return;
    }
    // check if out of bounds
    byte block_index = octree->value - 1;
    if (block_index >= blocks_length) {
        zox_loge("Vode Block ID OOB [%i of %i]",
            block_index,
            blocks_length);
        return;
    }
    if (!is_vode[block_index]) {
        return;
    }
    // Remove and return if not a World Block
    /*entity block_prefab = block_prefabs[block_index];
    if (!block_prefab) {
        return;
    }*/
    /*if (!zox_is_linked_any(world, block, BlockPrefabLink)) {
        return;
    }*/
    // + spawn block vox
    // if exists already, shouldn't we check if is the same block vox type?
    // if exists, and is same type, return!
    // read lock here?
    // NOTE: If air or already spawned, return
    if (!octree->value || is_linked_VoxelNode(octree)) {
        return;
    }
    // getters
    //int3 chunk_position = zox_getv(chunk, ChunkPosition);
    // byte octree_depth = zox_getv(chunk, NodeDepth);
    // calculations
    // TODO: If loaded vox model, we need to scale based on the mesh we are using
    float3 positionf = byte3_to_float3(position);
    positionf = float3_scale1(positionf, data->terrain_block_scale);
    positionf = float3_add(
        positionf,
        data->chunk_positionf);
    positionf = float3_add(
        positionf,
        float3_single(-data->chunk_scalev * 0.5f));
    int3 positionv = int3_add(
        byte3_to_int3(position),
        chunk_block_position);
    entity block = blocks[block_index];
    if (data->leaving && vode_fade_back(world, data, octree, block, position)) {
        return;
    }
    // a model bigger than a block grows from this voxel, its base: its cube's corner at the voxel's, not centred on it,
    //  turned about the base to its direction (its block data, items/fun/multi_block.c); a facing one (BlockFacing, a
    //  chest) a block a side turned about its middle
    //  - its cube from its size (block_cube_blocks), not its model's depth (capped at the lods' last: a lamp's at Res 5)
    const byte cube = block_cube_blocks(world, block);
    byte direction = 0;
    if (cube > 1 || zox_has(block, BlockFacing)) {
        const byte block_data = zox_has(chunk, BlockDatas) ? get_block_data(zox_get(chunk, BlockDatas), position) : 0;
        direction = block_data_direction(block_data);
    }
    if (cube > 1) {
        const float3 to_centre = float3_single((cube - 1) * 0.5f * data->terrain_block_scale);
        positionf = float3_add(positionf, float4_rotate_float3(block_direction_rotation(direction), to_centre));
    }
    spawned_block_vox(
        world,
        octree,
        chunk,
        block_index,
        block,
        position,
        positionv,
        positionf,
        data->chunk_scalev,
        data->render_disabled,
        data->render_depth,
        block_direction_rotation(direction)
    );
}

// TODO: Break this up into two systems:
//      - Triggered by VoxelNodePostDirty or ChunkLodDirty
// Triggers: [VoxelNodeDirty] + [RenderDistanceDirty]
// new chunks' block voxes (grass, flowers) a frame at most: a chunk spawns many, chunks streaming in
//  together spawned hundreds in one frame (lag spikes), the rest wait for the next frame
//  - only first spawns wait, a chunk with its block voxes changed (a block placed) updates straight away
#define vodes_new_chunks_per_frame 2
uint vodes_spawn_frame = UINT32_MAX;
uint vodes_new_chunks_this_frame = 0;

void vodes_spawn_system(iter* it) {
    zox_sys_on_begin();
    if (zox_disable_vodes) {
        return;
    }
    if (vodes_spawn_frame != ecs_run_count) {
        vodes_spawn_frame = ecs_run_count;
        vodes_new_chunks_this_frame = 0;
    }
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(NodeDepth);
    zox_sys_in(Invisible);
    zox_sys_in(RenderDistance);
    zox_sys_in(Position3D);
    zox_sys_in(ChunkPosition);
    zox_sys_out(VoxelNode);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(NodeDepth, depth);
        zox_sys_i(Invisible, render_disabled);
        zox_sys_i(RenderDistance, render_distance);
        zox_sys_i(Position3D, position);
        zox_sys_i(ChunkPosition, chunk_position);
        zox_sys_o(VoxelNode, octree);
        byte is_dirty = zox_has(e, VoxelNodePostDirty);
        //byte is_lod_dirty = zox_has(e, ChunkLodDirty) &&
        //    zox_getv(e, ChunkLodDirty);
        byte has_vodes = zox_has(e, BlocksSpawned);
        if (!(is_dirty || !has_vodes)) {
            continue;
        }
        // a chunk's first spawn (new chunks come dirty from generating), not one already spawned
        if (!has_vodes) {
            if (vodes_new_chunks_this_frame >= vodes_new_chunks_per_frame) {
                continue;
            }
            vodes_new_chunks_this_frame++;
        }
        // either voxel octree is dirty, or we are spawning for first time based on distance changes
        entity terrain = zox_get_parent(world, e);
        if (!zox_valid(terrain)) {
            continue;
        }
        entity realm = zox_get_parent(world, terrain);
        if (!zox_valid(realm)) {
            continue;
        }
        //  base off render distance
        byte terrain_depth = zox_getv(terrain, NodeDepth);
        float terrain_scale = zox_getv(terrain, BlockScale);
        /*byte can_spawn_vodes = render_depth->value == terrain_depth;
        if (!can_spawn_vodes) {
            continue;
        }*/
        byte block_depth = camera_distance_to_block_depth(render_distance->value);
        // write_lock_VoxelNode(octree);
        // TODO: Cache these
        const BlockLinks* blocks = zox_get(realm, BlockLinks);
        if (!blocks->length) {
            continue;
        }
        byte is_vode[blocks->length];
        zero_memory(is_vode, blocks->length);
        for (ushort j = 0; j < blocks->length; j++) {
            entity block = blocks->value[j];
            if (!zox_valid(block)) {
                continue;
            }
            is_vode[j] = zox_is_linked_any(world, block, BlockPrefabLink) &&
                zox_valid(zox_get_link(world, block, BlockPrefabLink));
        }
        float block_scale = get_chunk_scale(
            depth->value,
            terrain_depth,
            terrain_scale);
        // why we do this?
        float3 positionf = float3_add(
            position->value,
            float3_single(terrain_scale));

        ushort chunk_length = octree_size(depth->value);
        int3 chunk_block_position = get_chunk_block_position(
            chunk_position->value,
            int3_single(chunk_length));

        UpdateBlockEntities data = {
            .chunk_scalev = block_scale,
            .terrain_block_scale = terrain_scale,
            .chunk_positionf = positionf,
            .render_depth = block_depth,
            .render_disabled = render_disabled->value,
            .leaving = vodes_leaving(world, e),
        };
        spawn_vodes_dive(
            world,
            &data,
            e,
            blocks->length,
            is_vode,
            blocks->value,
            octree,
            byte3_zero,
            0,
            depth->value,
            chunk_block_position);
        if (data.leaving) {
            dispose_entity_array_d(data.leaving);
        }
        if (!has_vodes) {
            zox_add(e, BlocksSpawned);
        }
    }
    zox_sys_on_end();
} zoxd_system(vodes_spawn_system);
