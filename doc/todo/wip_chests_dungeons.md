# WIP: chest fixes and dungeon walls, light, stairs (branch wip/chests-dungeons)

## Chests (nearly done)
- One model: the block's ModelLink is the whole chest; opened, two clones of it (prefab_chest_part, CloneVox) are cut
  by chest_mask_part (models/gen/furniture.c) into body and lid (vodes/chests sys/parts.c, sys/lid.c); shut, whole again
- Facing: BlockFacing tag, block_place_data (chunks3 fun/block_data.c), vodes3 sys/spawn.c turns BlockFacing voxes
- Passing: chest_mask, chest_facing, chest_lid, chest_loot
- TODO: chest_open segfaults as the player settles (before a chest is placed): addr2line the backtrace in
  tst/chest_open.log. Also clone_vox_system clones one depth per call: check chest_part_mask_system waits till the
  clone is complete (parts may be empty)
- TODO: docs (doc/modules/vodes.md Chests still describes LidModelLink/ItemModelLink), rerun bsh/tools/view_chest.sh

## Dungeons (code written, untested)
- Walls 2-5 thick per dungeon (dungeon_wall_thickness, DungeonBox.wall), rooms margin dungeon_wall_max
- Glow stones in walls (geometry.c dungeon_box_lights, dungeon_voxel_light), written at full detail
- Stairs exit (layout.c dungeon_layout_stairs, surface callback), shaft fallback
- TODO: region.c set box.wall from the dungeon (DungeonWall on dungeon entity, ins/layout.c) and real bounds in
  dungeons_reaching (stairs leave the zone); sys/spawn.c call dungeon_layout_stairs with a TerrainHeights surface fn
  before the shaft; tests (layout spacing/stairs, chunks lights), dungeon_view tool on stairs, map.c, docs
