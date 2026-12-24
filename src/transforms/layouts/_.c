// Anchor/Grid Aware Positioning for our UIs and 2D Games!
//  - a 2D element is a centre and size in whole pixels, drawn with its edges on whole pixels: an odd size half a pixel
//    over, away from its anchor (fun/pixels.c); a resize keeps an edge on its pixel (layout_resized_centre)
//  - MeshAlignment, where its mesh sits on its position, is here with the alignments (dat/alignment.c)
//  - doc/modules/uis.md (Pixel edges and resizing)
float zox_depth_per_layer3 = 0; //  0.1f;
float zox_depth_per_layer = 0.001f;
uint layouts2_children_capacity = 255;  // for big ass text
#include "com/_.c"
#include "dat/_.c"
#include "pre/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "ins/_.c"
#include "containers/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_layouts(ecs* world) {
    zox_module(layouts);
    zox_components_layouts2(world);
    zox_systems_layouts2(world);
    spawn_prefabs_layouts2(world);
    zox_add_module(containers);
#ifdef zox_tests
    zox_tsts_layouts();
#endif
}
