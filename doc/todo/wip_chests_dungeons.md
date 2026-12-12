# WIP: chest fixes and dungeon walls, light, stairs (branch wip/chests-dungeons)

## Chests (nearly done)
- One model: the block's ModelLink is the whole chest; opened, two clones of it (prefab_chest_part, CloneVox) are cut
  by chest_mask_part (models/gen/furniture.c) into body and lid (vodes/chests sys/parts.c, sys/lid.c); shut, whole again
- Facing: BlockFacing tag, block_place_data (chunks3 fun/block_data.c), vodes3 sys/spawn.c turns BlockFacing voxes
- Passing: chest_mask, chest_facing, chest_lid, chest_loot
- Fixed: chest_open's segfault (instanced voxes have no Rotation3D; it reads ChestRestRotation)
- TODO chest_open fails 2: (1) ChestRestRotation is identity for direction 1: zox_tst_place_supported may not write a
  single block's data, or chest_on_spawned reads BlockDatas before it's set; (2) stuck at stage 2, the lid never
  swings: its parts never ready (chest_part_ready: masked and MeshRenderCount > 0); clone_vox_system copies one depth
  per call (clone_at_depth_VoxelNode), so the parts are likely empty or unmeshed
- TODO: docs (doc/modules/vodes.md Chests still describes LidModelLink/ItemModelLink), rerun bsh/tools/view_chest.sh

## Dungeons (code written, untested)
- Walls 2-5 thick per dungeon (dungeon_wall_thickness, DungeonBox.wall), rooms margin dungeon_wall_max
- Glow stones in walls (geometry.c dungeon_box_lights, dungeon_voxel_light), written at full detail
- Stairs exit (layout.c dungeon_layout_stairs, surface callback), shaft fallback
- Done: DungeonWall on the dungeon, boxes in chunks get it (region.c); dungeons module tests pass (4/4)
- TODO: real bounds in
  dungeons_reaching (stairs leave the zone); sys/spawn.c call dungeon_layout_stairs with a TerrainHeights surface fn
  before the shaft; tests (layout spacing/stairs, chunks lights), dungeon_view tool on stairs, map.c, docs
