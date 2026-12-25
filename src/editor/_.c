/*
 * +------------------------------------------------------+
 * | Zox Module: Editor                                   |
 * |                                                      |
 * |  Tools - Inspectors - Gizmos - Debugging - Editing   |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *  Keys (debug player):
 *  - y: hierarchy, the entity tree, click a row to inspect it
 *  - n: files, browse resources and saves and inspect file metadata
 *  - u: inspector, an entity's components, click an entity component to follow it
 *  - z: fps display (the "FPS" setting, in release builds too: the only editor ui there)
 *  - x: profiler (frame times)
 *  - c: debug label, set its text with set_prefab_debug_label
 *  - inspect_entity: points an open inspector at an entity (used by debug spawners)
 *  - test: bash bsh/tst.sh editor
 */
DebugLabelEvent local_debug_label;
byte zox_fps_display = 0;       // setting "FPS": each player's fps display, top right in 2D (fps_display_show_system)
// on 3D huds: metres from the head, low on the view's left, under where the menus sit (top right, it was over the
//  options' rows on a headset: Quest play test, 2026-12-19)
float3 fps_display3_offset = { -0.2f, -0.13f, -0.5f };
float fps_display3_height = 0.025f;                     // metres tall
byte fps_display3_chars = 10;                           // its root's width in characters ("60 [58-61]")
byte editor_overlay_layer = 232;
double time_update_debug_label_system_rate = 5;
#include "set/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "fun/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "dbg/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_editor(ecs* world) {
    zox_module(editor);
    zox_components_editor(world);
    zox_systems_editor(world);
    spawn_prefabs_editor(world);
    spawn_editor_icons(world);
    zox_events_editor(world);
    spawn_music_view(world);
    spawn_graph_view(world);
#ifdef zox_tests
    zox_tsts_editor();
#endif
}
