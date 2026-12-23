/*
 * +------------------------------------------------------+
 * | Zox Module: Tile Terrains                            |
 * |                                                      |
 * |  2D worlds of tiles - Bodies on them                 |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *      - a terrain is a Chunk2Parent, its tiles its realm's 2D blocks; a block's BlockCollider says it's solid
 *      - doc/modules/physics.md, Tiles
 *
 * */

#include "fun/_.c"
#include "ins/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_tile_terrains(ecs* world) {
    zox_module(tile_terrains);
    zox_systems_tile_terrains(world);
#ifdef zox_tests
    zox_tsts_tile_terrains();
#endif
}
