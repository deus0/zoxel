#include "element3.c"
#include "frame.c"
#include "glyph.c"
#include "canvas3.c"
#include "canvas3_textured.c"
#include "text3_mapped.c"
entity prefab_element3;
entity prefab_frame3;
entity prefab_text3;
entity prefab_text3_mapped;
entity prefab_zigel3;
entity prefab_canvas3;

void spawn_prefabs_canvas3(ecs *world) {
    // Base
    prefab_canvas3 = spawn_prefab_canvas3(world);   // basic transform
    prefab_element3 = spawn_prefab_element3(world, prefab_layout3_child);
    // Elements
    prefab_frame3 = spawn_prefab_frame3(world, prefab_element3);
    prefab_zigel3 = spawn_prefab_glyph(world, prefab_element3);
    prefab_text3 = spawn_prefab_text(
        world,
        prefab_layout3_child,
        prefab_zigel3);
    prefab_text3_mapped = spawn_prefab_text3_mapped(world, prefab_text3);
}