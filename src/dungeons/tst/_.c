// Dungeons' tests: the graph (layout.c), its voxels in chunks (chunks.c), both pure; regions spawning dungeons and
//  their layouts (spawn.c), chunks carving them as they generate (states.c), bare entities; a chunk's generate steps
//  in order (chunk_generate.c); a character inside one (in_dungeon.c); its marker on a map (map_marker.c)
#include "layout.c"
#include "dungeon_cells.c"
#include "chunks.c"
#include "room_blocks.c"
#include "spawn.c"
#include "states.c"
#include "chunk_generate.c"
#include "in_dungeon.c"
#include "map_marker.c"
#include "inside.c"

// pure tests: ready on their first frame
byte zox_tst_dungeons_pure_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tsts_dungeons() {
    zox_tst_add("dungeon_layouts", zox_tst_dungeons_pure_ready, zox_tst_dungeon_layouts_check, 10);
    zox_tst_add("dungeon_cells", zox_tst_dungeons_pure_ready, zox_tst_dungeon_cells_check, 10);
    zox_tst_set_setup("dungeon_cells", NULL, 1);
    zox_tst_add("dungeon_inside", zox_tst_dungeon_inside_ready, zox_tst_dungeon_inside_check, 10);
    zox_tst_set_setup("dungeon_inside", NULL, 1);
    zox_tst_add("dungeon_chunks", zox_tst_dungeons_pure_ready, zox_tst_dungeon_chunks_check, 10);
    zox_tst_add("dungeon_room_blocks", zox_tst_dungeons_pure_ready, zox_tst_dungeon_room_blocks_check, 10);
    zox_tst_add("dungeons_spawn", zox_tst_dungeons_spawn_ready, zox_tst_dungeons_spawn_check, 10);
    zox_tst_set_setup("dungeons_spawn", NULL, 1);
    zox_tst_add("dungeon_chunk_states", zox_tst_dungeon_chunk_states_ready, zox_tst_dungeon_chunk_states_check, 10);
    zox_tst_set_setup("dungeon_chunk_states", NULL, 1);
    zox_tsts_chunk_generate();
    zox_tst_add("in_dungeon", zox_tst_in_dungeon_ready, zox_tst_in_dungeon_check, 10);
    zox_tst_set_setup("in_dungeon", NULL, 1);
    zox_tst_add("map_dungeon_marker", zox_tst_map_dungeon_marker_ready, zox_tst_map_dungeon_marker_check, 10);
    zox_tst_set_setup("map_dungeon_marker", NULL, 1);
}
