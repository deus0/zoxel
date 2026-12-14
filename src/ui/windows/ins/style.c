// windows' element styles, the engine's neutral defaults (a game sets its own from its theme)
void zox_styles_windows(ecs* world) {
    spawn_element_style(world, zox_id(Window), (color) { 30, 30, 34, 210 }, (color) { 44, 44, 44, 177 });
    const entity header = spawn_element_style(world, zox_id(Header), (color) { 50, 50, 56, 210 }, (color) { 44, 44, 44, 222 });
    set_style_fonts(world, header, (color) { 220, 220, 220, 177 }, (color) { 40, 40, 40, 227 });
    spawn_element_style(world, zox_id(WindowFooter), (color) { 40, 40, 46, 210 }, (color) { 44, 44, 44, 177 });
    const entity close = spawn_element_style(world, zox_id(CloseButton), (color) { 12, 12, 16, 222 }, (color) { 66, 66, 66, 222 });
    set_style_fonts(world, close, (color) { 144, 144, 144, 222 }, (color) { 44, 44, 44, 222 });
}
