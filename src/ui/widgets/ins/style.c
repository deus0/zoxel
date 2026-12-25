// widgets's element styles, the engine's neutral defaults (a game sets its own from its theme)
void zox_styles_widgets(ecs* world) {
    const entity button = spawn_element_style(world, zox_id(Button), (color) { 43, 44, 53, 255 }, (color) { 155, 155, 155, 255 });
    set_style_fonts(world, button, (color) { 155, 155, 155, 255 }, (color) { 5, 5, 5, 255 });
    set_style_selected(world, button, (color) { 43, 44, 53, 255 }, (color) { 43, 44, 53, 255 }, (color) { 70, 70, 80, 255 });
    const entity disabled = spawn_element_style(world, zox_id(ButtonDisabled), (color) { 30, 30, 34, 255 }, (color) { 155, 155, 155, 255 });
    set_style_fonts(world, disabled, (color) { 80, 80, 80, 255 }, (color) { 5, 5, 5, 255 });
    const entity icon_label = spawn_element_style(world, zox_id(IconLabel), color_clear, color_clear);
    set_style_fonts(world, icon_label, color_white, color_gray);
    const entity popup = spawn_element_style(world, zox_id(Popup3), color_clear, color_clear);
    set_style_fonts(world, popup, color_white, (color) { 15, 15, 15, 255 });
    const entity frame = spawn_element_style(world, zox_id(Frame), color_white, color_black);
    set_style_selected(world, frame, (color) { 90, 100, 120, 255 }, color_white, color_white);
    spawn_element_style(world, zox_id(ElementHandle), color_black, color_white);
    spawn_element_style(world, zox_id(IconOverlay), (color) { 120, 120, 128, 144 }, (color) { 0, 0, 0, 144 });
    const entity bar = spawn_element_style(world, zox_id(Elementbar), (color) { 36, 56, 64, 240 }, (color) { 120, 220, 210, 255 });
    set_style_fonts(world, bar, bar_font_fill, bar_font_outline);
    spawn_element_style(world, zox_id(BarFront), (color) { 64, 240, 220, 255 }, color_black);
}

static void spawn_workspace_styles(ecs* world) {
    const struct { entity role; color fill, outline, text; } styles[] = {
        { zox_id(WorkspaceSurface), { 16, 21, 29, 255 }, { 34, 43, 55, 255 }, { 219, 229, 241, 255 } },
        { zox_id(PanelSurface), { 30, 39, 51, 255 }, { 62, 78, 96, 255 }, { 230, 237, 246, 255 } },
        { zox_id(PanelHeader), { 47, 67, 90, 255 }, { 66, 88, 112, 255 }, { 235, 241, 248, 255 } },
        { zox_id(PanelEntry), { 30, 65, 53, 255 }, { 63, 108, 88, 255 }, { 210, 240, 220, 255 } },
        { zox_id(PanelExit), { 65, 49, 35, 255 }, { 128, 95, 59, 255 }, { 249, 224, 186, 255 } },
        { zox_id(PanelInset), { 19, 26, 36, 255 }, { 50, 64, 81, 255 }, { 219, 230, 242, 255 } },
        { zox_id(PanelCaption), { 30, 39, 51, 255 }, { 45, 57, 71, 255 }, { 169, 187, 207, 255 } },
    };
    for (size_t i = 0; i < sizeof(styles) / sizeof(*styles); i++) {
        const entity style = spawn_element_style(world, styles[i].role, styles[i].fill, styles[i].outline);
        set_style_fonts(world, style, styles[i].text, color_clear);
    }
}
