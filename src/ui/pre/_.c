#include "element.c"
#include "element_textured.c"
// entity prefab_element_invisible;  // TODO: Remove this, just use layout2
entity prefab_element;      // has a texture and renderer, good for setting
entity prefab_element_frame;   // rename to element_frame


// this is all UI interaction
void prefab_add_navigator(ecs *world, entity e) {
    zox_add(e, DeviceNavigator);
    zox_add(e, Navigator);
    zox_set(e, NavigatorState, { 0 })
    zox_set(e, NavigatorTimer, { 0 })
    zox_set(e, SlideTimer, { 0 })
}

void spawn_prefabs_elements(ecs *world) {
    prefab_element = spawn_prefab_element(world, prefab_layout2);
    prefab_element_frame = spawn_prefab_ui_textured(world, prefab_element);
    prefab_add_navigator(world, prefab_gamepad);
}
