# The player's shirt fitted to its build

Why: shirts have a model per body build (61b63b663, gear_builds_spawn in src/parts/fun/build.c), picked by
part_build_model in build_body_parts (src/parts/sys/combine.c) through the vox's parent's BodyBuild. A log there
showed every body part found its build group, but the player's shirt didn't: the player wears the average fit,
stretched. NPCs' shirts may differ. Clothes fitted to each wearer is a later plan (clothes_fit.md, parked).

## Goal 1: why the player's shirt has no build group (a report, no code)
Pattern: doc/modules/parts.md
Find how the player's shirt is made and given (gam/zoxel/characters/sys/equipment.c spawn_realm_shirt_rips; the player's spawn
and its shirt slot), whether the player's item is the realm's item or a copy, what its model link points at, and so
why item_get_max_depth_vox gives a vox whose parent has no BodyBuild. Check an NPC's shirt the same way.
Report the cause with file:line references and the smallest fix. No code change, no commit.

## Goal 2: the fix
Written after goal 1's report.
