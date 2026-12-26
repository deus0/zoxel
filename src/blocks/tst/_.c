// tst: zoxel_block_graphs, the game's own block graphs (blocks/ins), as the engine's block_vox_graphs checks its own:
//  each one's vox has voxels, each in its palette, another of the same seed the same voxel for voxel
//  - a block with its own graph adds its case here
//  - run: bash bsh/tst.sh zoxel_block_graphs
entity zox_tst_clay_pot_graph = 0;      // a realm's own in the game, one for the test
entity zox_tst_torch_graphs[2];          // stood, leant from a side
entity zox_tst_vines_graph = 0, zox_tst_mossy_wall_graph = 0;
const zox_tst_block_vox_case zox_tst_zoxel_blocks[] = {
    { "pot plant", &block_graph_pot_plant, { 150, 90, 60, 255 }, 1, 0, 0, { 0 }, 5 },
    { "bookshelf", &block_graph_bookshelf, { 120, 80, 45, 255 }, 2, 0, 0, { 0 }, 5 },
    { "barrel", &block_graph_barrel, { 120, 80, 45, 255 }, 3, 0, 0, { 0 }, 5 },
    { "crate", &block_graph_crate, { 120, 80, 45, 255 }, 4, 0, 0, { 0 }, 5 },
    { "anvil", &block_graph_anvil, { 70, 70, 75, 255 }, 5, 0, 0, { 0 }, 5 },
    { "hay bale", &block_graph_hay_bale, { 210, 180, 90, 255 }, 6, 0, 0, { 0 }, 5 },
    { "woodpile", &block_graph_woodpile, { 120, 80, 45, 255 }, 7, 0, 0, { 0 }, 5 },
    { "flower box", &block_graph_flower_box, { 120, 80, 45, 255 }, 8, 0, 0, { 0 }, 5 },
    { "lantern post", &block_graph_lantern_post, { 120, 80, 45, 255 }, 9, 0, 0, { 0 }, 5 },
    { "beehive", &block_graph_beehive, { 120, 80, 45, 255 }, 10, 0, 0, { 0 }, 5 },
    { "cauldron", &block_graph_cauldron, { 70, 70, 75, 255 }, 11, 0, 0, { 0 }, 5 },
    { "weapon rack", &block_graph_weapon_rack, { 120, 80, 45, 255 }, 12, 0, 0, { 0 }, 5 },
    { "clay pot", &zox_tst_clay_pot_graph, { 150, 90, 60, 255 }, 15, 0, 0, { 0 }, 5 },
    { "torch", &zox_tst_torch_graphs[0], { 120, 80, 45, 255 }, 16, 0, 0, { 0 }, 5 },
    { "torch mounted", &zox_tst_torch_graphs[1], { 120, 80, 45, 255 }, 17, 0, 0, { 0 }, 5 },
    { "ice", &block_graph_ice, { 200, 220, 235, 255 }, 13, 0.1f, 0, { 0 }, 5 },
    { "mossy stone", &block_graph_mossy_stone, { 110, 110, 120, 255 }, 14, 0.15f, 80, { 70, 120, 50, 255 }, 5 },
    { "mossy dungeon wall", &zox_tst_mossy_wall_graph, { 70, 70, 80, 255 }, 18, 0, 0, { 70, 120, 50, 255 }, 5 },
    { "vines", &zox_tst_vines_graph, { 70, 120, 50, 255 }, 19, 0, 0, { 0 }, 5 },
};
#define zox_tst_zoxel_blocks_count (int) (sizeof(zox_tst_zoxel_blocks) / sizeof(zox_tst_block_vox_case))
entity zox_tst_zoxel_block_voxes[zox_tst_zoxel_blocks_count][2];   // a case's vox, another of its seed

byte zox_tst_zoxel_block_graphs_ready(ecs* world) {
    if (!zox_tst_zoxel_block_voxes[0][0]) {
        zox_tst_clay_pot_graph = spawn_block_graph_clay_pot(world, 0);
        zox_tst_torch_graphs[0] = spawn_block_graph_torch(world, 0);
        zox_tst_torch_graphs[1] = spawn_block_graph_torch_mounted(world, 0);
        zox_tst_vines_graph = spawn_block_graph_vines(world, 0, 7);
        zox_tst_mossy_wall_graph = spawn_block_graph_mossy(world, 0, "block mossy dungeon wall", dungeon_wall_motif);
        for (int i = 0; i < zox_tst_zoxel_blocks_count; i++) {
            for (int j = 0; j < 2; j++) {
                zox_tst_zoxel_block_voxes[i][j] = zox_tst_block_vox_spawn(world, &zox_tst_zoxel_blocks[i],
                    zox_tst_zoxel_blocks[i].seed);
            }
        }
        return 0;
    }
    zox_tst_waiting = "the game's block voxes to generate";
    for (int i = 0; i < zox_tst_zoxel_blocks_count; i++) {
        if (zox_has(zox_tst_zoxel_block_voxes[i][0], Generating) || zox_has(zox_tst_zoxel_block_voxes[i][1], Generating)) {
            return 0;
        }
    }
    return 1;
}

void zox_tst_zoxel_block_graphs_check(ecs* world) {
    for (int i = 0; i < zox_tst_zoxel_blocks_count; i++) {
        const char* name = zox_tst_zoxel_blocks[i].name;
        int solid;
        const int same = zox_tst_block_vox_diff(world, zox_tst_zoxel_block_voxes[i][0], zox_tst_zoxel_block_voxes[i][1], &solid);
        const int unpainted = zox_tst_block_vox_unpainted(world, zox_tst_zoxel_block_voxes[i][0]);
        zox_log("[tst] [metric] zoxel_block_graphs [%s] [%i] solid voxels, [%i] differ from its seed's", name, solid, same);
        zox_tst_check(solid > 0, "[%s] its vox has no voxels", name);
        zox_tst_check(same == 0, "[%s] [%i] voxels differ from another of the same seed", name, same);
        zox_tst_check(!unpainted, "[%s] [%i] voxels past its palette", name, unpainted);
    }
}

#include "motifs.c"
#include "dungeon.c"
#include "vodes/_.c"

void zox_tsts_zoxel_blocks(ecs* world) {
    zox_tsts_zoxel_vodes(world);
    zox_tst_add("zoxel_block_graphs", zox_tst_zoxel_block_graphs_ready, zox_tst_zoxel_block_graphs_check, 30);
    zox_tst_add("zoxel_block_motifs", zox_tst_maths_ready, zox_tst_zoxel_motifs_check, 30);
    zox_tst_add("zoxel_dungeon_blocks", zox_tst_maths_ready, zox_tst_zoxel_dungeon_blocks_check, 30);
}
