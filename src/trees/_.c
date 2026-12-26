/*
 * zoxel's trees: models of fine voxels many blocks high (doc/design/trees.md), not trees of whole blocks
 *
 *  - ins/ their graph, of limbs and clumps (doc/modules/models.md#limbs), and one in its wood and leaves' colours
 *  - dbg/ pictures of them (--trees, bash bsh/tool.sh view_voxel_trees)
 *  - only models yet: nothing puts them in a world
 */
#include "com/_.c"
#include "ins/tree.c"
#include "dbg/view.c"

void import_zoxel_trees(ecs* world) {
    zox_module(zoxel_trees);
    zox_components_zoxel_trees(world);
    trees_view_register(world);
}
