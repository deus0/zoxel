# WIP: chest fixes

## Chests (nearly done)
- One model: the block's ModelLink is the whole chest; opened, two clones of it (prefab_chest_part, CloneVox) are cut
  by chest_mask_part (models/gen/furniture.c) into body and lid (vodes/chests sys/parts.c, sys/lid.c); shut, whole again
- Facing: BlockFacing tag, block_place_data (chunks3 fun/block_data.c), vodes3 sys/spawn.c turns BlockFacing voxes
- TODO chest_open fails 2: (1) ChestRestRotation is identity for direction 1: zox_tst_place_supported may not write a
  single block's data, or chest_on_spawned reads BlockDatas before it's set; (2) stuck at stage 2, the lid never
  swings: its parts never ready (chest_part_ready: masked and MeshRenderCount > 0); clone_vox_system copies one depth
  per call (clone_at_depth_VoxelNode), so the parts are likely empty or unmeshed
- TODO: docs (doc/modules/vodes.md Chests still describes LidModelLink/ItemModelLink), rerun bsh/tools/view_chest.sh
