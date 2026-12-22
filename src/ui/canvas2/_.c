// the 2D canvas: the screen's root, its resize, its fades and its elements' meshes (the 3D one: ui/canvas3)
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "dbg/_.c"

void import_canvas2(ecs* world) {
    zox_module(canvas2);
    zox_systems_canvas2(world);
    prefab_canvas = spawn_prefab_canvas(world, prefab_layout2_root);
}
