// a block a file: its realm spawn, and its graph and palette if only this game draws it (doc/patterns/blocks.md)
// a realm's
#include "obsidian.c"
#include "bricks.c"
#include "rose.c"
#include "glow_stone.c"
#include "bed.c"
#include "door.c"
#include "water.c"
#include "street_lamp.c"
#include "oil.c"
#include "gravity_cube.c"
#include "chest.c"
#include "ore.c"
#include "table.c"
#include "table_lamp.c"
#include "stairs.c"
#include "window.c"
#include "pot_plant.c"
#include "bookshelf.c"
#include "barrel.c"
#include "crate.c"
#include "anvil.c"
#include "hay_bale.c"
#include "woodpile.c"
#include "flower_box.c"
#include "lantern_post.c"
#include "beehive.c"
#include "cauldron.c"
#include "weapon_rack.c"
#include "sign.c"
#include "torch.c"
#include "turret.c"
#include "clay_pot.c"
#include "dungeon_wall.c"
#include "dungeon_floor.c"
#include "dungeon_ceiling.c"
#include "dungeon_debris.c"
#include "vines.c"
#include "bones.c"
// a biome's
#include "dirt.c"
#include "sand.c"
#include "stone.c"
#include "wood.c"
#include "leaves.c"
#include "tree.c"
#include "road.c"
#include "soil_grass.c"
#include "grass.c"
#include "debris.c"
#include "decayed.c"
#include "stalks.c"
#include "snow.c"
#include "gravel.c"
#include "clay.c"
#include "sandstone.c"
#include "basalt.c"
#include "mud.c"
#include "red_sand.c"
#include "ice.c"
#include "mossy_stone.c"
#include "limestone.c"
#include "peat.c"
#include "loam.c"
#include "slate.c"
#include "granite.c"

// the game's own block graphs, once, before any realm (the engine's: spawn_block_graphs)
void spawn_zoxel_block_graphs(ecs* world) {
    block_graph_pot_plant = spawn_block_graph_pot_plant(world);
    block_graph_bookshelf = spawn_block_graph_bookshelf(world);
    block_graph_barrel = spawn_block_graph_barrel(world);
    block_graph_crate = spawn_block_graph_crate(world);
    block_graph_anvil = spawn_block_graph_anvil(world);
    block_graph_hay_bale = spawn_block_graph_hay_bale(world);
    block_graph_woodpile = spawn_block_graph_woodpile(world);
    block_graph_flower_box = spawn_block_graph_flower_box(world);
    block_graph_lantern_post = spawn_block_graph_lantern_post(world);
    block_graph_beehive = spawn_block_graph_beehive(world);
    block_graph_cauldron = spawn_block_graph_cauldron(world);
    block_graph_weapon_rack = spawn_block_graph_weapon_rack(world);
    block_graph_ice = spawn_block_graph_ice(world);
    byte glow;
    block_graph_mossy_stone = spawn_block_graph_mossy(world, 0, "block mossy stone", block_motif(&motifs_stone, motif_slabs, 1, &glow));
}
