/*
 * zoxel's trees: models of fine voxels many blocks high (doc/design/trees.md), not trees of whole blocks
 *
 *  - ins/ their graph, of limbs and clumps (doc/modules/models.md#limbs), and one in its wood and leaves' colours
 *  - only models yet: nothing puts them in a world
 */
#include "ins/tree.c"

void import_zoxel_trees(ecs* world) {
    zox_module(zoxel_trees);
}
