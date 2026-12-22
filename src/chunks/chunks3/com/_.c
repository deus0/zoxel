zox_tag(Chunk3);
zox_tag(ColorChunk);
zox_tag(LinkChunk);
zox_tag(VoxelNodeDirty);
zox_tag(VoxelNodePostDirty);
zox_tag(ChunkUpdate);
// the sides a chunk's edits touched since its last ChunkUpdate (bit d: ChunkNeighbors' d), chunk_edit_sides_edited set
//  once any edit is: only those neighbours mesh again (meshing3/sys/trigger.c), the rest of its update's causes (load) all six
#define chunk_edit_sides_edited 64
zoxc_byte(ChunkEditSides);
zoxc_int3(ChunkPosition);
zoxc_int3(ChunkSize);
zoxc_byte(ChunkLodDirty);
zox_tag(BlocksSpawned);
zox_tag(UpdateEntitiesLod);    // a chunk with entities at a new distance: their lods to set (sys/entities_lod.c)
zox_tag(UpdateBlockScale);     // a chunk whose voxels change size: its BlockScale to set (sys/block_scale.c)
// weak: where entities are, not who owns them, so unloading a chunk never deletes what walked into it
//  - npcs are owned by their spawn chunk (ChunkCharacters), the player by its game
zoxc_arrayd_with_remove(ChunkEntities, entity)
zox_tag(ChunkLink);        // links to the chunk an entity is in, which holds it in its ChunkEntities

// Removes an entity from its old chunks ChunkEntities, when moved, unlinked or destroyed
void on_unlink_ChunkLink(ecs* world, entity e, entity chunk) {
    if (!zox_valid(chunk) || !zox_has(chunk, ChunkEntities)) {
        return;
    }
    ChunkEntities* entities = zox_getm(chunk, ChunkEntities);
    remove_from_ChunkEntities(entities, e);
}
#define chunk_neighbors_length 6
zoxc_array(ChunkNeighbors, entity, chunk_neighbors_length);
zoxc_float(RaycastRange);
#include "voxels.c"
#include "bones.c"
#include "queue.c"
#include "damage.c"
// Voxes
zox_tag(Vox);
// zoxc_byte(ChunkLod);    // we using this??!?!
zoxc_hashmap(ChunkLinks, int3)
// operations
zoxc_byte(CloneVox);
zox_tag(CloneVoxLink);
zox_tag(VoxLink);          // links to a child vox that holds voxel data, i.e. a characters vox
zox_tag(VoxOwner);         // has a child vox, linked with VoxLink
zox_tag(CombineVox);
zoxc_entitiesw(CombineList);
zoxc_arrayd(CombinePositions, byte3);
zoxc_arrayd(CombineDepths, byte);   // depth to sample each CombineList vox at
zoxc_arrayd(CombineHeights, byte);  // each CombineList vox's height placed (its rows repeated or skipped), 0 its own
// a colored model's material id a palette entry (ColorRGBs' index), as MagicaVoxel's: zox_block_material_* (solid,
//  liquid: see through); only on a model with more than solid (none: all solid, vox_material_table)
zoxc_arrayd(MaterialIDs, byte);
// blocks' own data in their chunk, for the few that have it (a bed's direction, a filler's offset), fun/block_data.c:
//  entries packed in one buffer, each its position (3 bytes), length (1) and data (length bytes)
zoxc_arrayd(BlockDatas, byte);
// blocks switched on in their chunk (a door open, a gravity cube on), a byte a voxel, 0 off (fun/active.c): saved with
//  it; later a wire's power level. Nothing on: one node, 0
typedef struct {
    void* ptr;
    byte value;
} ActiveOctree;
zoxc_octree_basic(ActiveOctree, 0);

// ChunkLodDirty
// - chunk_lod_system
// - chunk_mesh_spawn2_system
// - chunk_mesh_transition_system
#define zox_chunk_lod_dirty_start 1
#define zox_chunk_lod_dirty_generate 1
#define zox_chunk_lod_dirty_generating 2
#define zox_chunk_lod_dirty_spawn 3
#define zox_chunk_lod_dirty_toggle 4
#define zox_chunk_lod_dirty_end 0


void zox_components_chunks3(ecs* world) {
    // zoxd_nf_tag
    // Types
    zoxd_tag(Chunk3);
    zoxd_tag(ColorChunk);
    zoxd_tag(LinkChunk);
    zoxd_tag(Vox);
    // Events
    zoxd_tag(VoxelNodeDirty);
    zoxd_tag(VoxelNodePostDirty);
    zoxd_tag(ChunkUpdate);
    // Data
    zoxd_byte(ChunkLodDirty);
    zoxd_byte(ChunkEditSides);
    zoxd_tag(BlocksSpawned);
    zoxd_tag_event(UpdateEntitiesLod);
    zoxd_tag_event(UpdateBlockScale);
    zoxd_int3(ChunkPosition);
    zoxd_int3(ChunkSize);
    // Links
    zoxd(ChunkNeighbors);
    // Pointers
    zoxd_octree(VoxelNode);
    zoxd(VoxelNodeLock);
    zoxd_octree(BoneNode);
    zoxd_octree(MaskOctree);
    zoxd_arrayd(CombineOver);
    zoxd_arrayd(CombineBones);
    zoxd_arrayd(CombineParents);
    zoxd_int3(FleshSize);
    zoxd_entitiesw(ChunkEntities);
    zoxd_nf_link(ChunkLink);
    zox_on_unlink(on_unlink_ChunkLink, ChunkLink);
    zoxd_queue(VoxelNodeQueue);
    // Voxes
    // zoxd_byte(ChunkLod);
    zoxd_hashmap(ChunkLinks);
    // operations
    zoxd_byte(CloneVox);
    zoxd_tag_event(CombineVox);
    zoxd_nf_link(CloneVoxLink);
    zoxd_nf_link(VoxLink);
    zoxd_tag(VoxOwner);
    zoxd_entitiesw(CombineList);
    zoxd_arrayd(CombinePositions);
    zoxd_arrayd(CombineDepths);
    zoxd_arrayd(CombineHeights);
    zoxd_arrayd(MaterialIDs);
    zoxd_arrayd(BlockDatas);
    zoxd_octree(ActiveOctree);
}
