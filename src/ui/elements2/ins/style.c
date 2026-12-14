// elements2's element styles, the engine's neutral defaults (a game sets its own from its theme)
void zox_styles_elements2(ecs* world) {
    const entity button = spawn_element_style(world, zox_id(Button), (color) { 43, 44, 53, 255 }, (color) { 155, 155, 155, 255 });
    set_style_fonts(world, button, (color) { 155, 155, 155, 255 }, (color) { 5, 5, 5, 255 });
    set_style_selected(world, button, (color) { 43, 44, 53, 255 }, (color) { 43, 44, 53, 255 }, (color) { 70, 70, 80, 255 });
    const entity disabled = spawn_element_style(world, zox_id(ButtonDisabled), (color) { 30, 30, 34, 255 }, (color) { 155, 155, 155, 255 });
    set_style_fonts(world, disabled, (color) { 80, 80, 80, 255 }, (color) { 5, 5, 5, 255 });
    spawn_element_style(world, zox_id(Frame), color_white, color_black);
    spawn_element_style(world, zox_id(ElementHandle), color_black, color_white);
    spawn_element_style(world, zox_id(IconOverlay), (color) { 120, 120, 128, 144 }, (color) { 0, 0, 0, 144 });
}
