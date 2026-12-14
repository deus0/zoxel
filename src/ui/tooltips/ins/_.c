
entity spawn_tooltip(
    ecs *world,
    entity prefab,
    entity canvas,
    entity device,
    entity zevice)
{
    // Sizing
    byte font_size = 5 * ui_scale;
    byte2 padding = (byte2) { 3 * ui_scale, 2  * ui_scale };
    int2 position = (int2) { -2 * ui_scale, -2 * ui_scale };
    // Misc
    entity parent = canvas;
    int layer = max_layers2D - 2;
    byte alignment = zox_alignment_top_right;
    float2 anchor = float2_one;
    // le spawn
    entity e = spawn_label(
        world,
        prefab,
        parent,
        position,
        anchor,
        padding,
        "",
        font_size,
        alignment,
        layer,
        style_fill(world, zox_id(Tooltip)),
        style_outline(world, zox_id(Tooltip)),
        style_font(world, zox_id(Tooltip)),
        style_font_outline(world, zox_id(Tooltip)));
    zox_name("tooltip");
    link_element_style(world, e, zox_id(Tooltip));
    zox_setv(e, Invisible, 1);
    zox_setv(e, OutlineThickness, 0);
    if (zox_valid(device)) {
        zox_set_link(world, e, DeviceLink, device);     // a 3D window's has none (shown under its selected ui)
    }
    if (zox_valid(zevice)) {
        zox_set_link(world, e, ZeviceLink, zevice);
    }
    /*
    if (zox_valid(local_mouse)) {
        entity pointer = zox_get_child_by_id(
            world,
            local_mouse,
            zox_id(ZevicePointer));
        if (zox_valid(pointer)) {
            zox_set_link(world, e, ZeviceLink, pointer);
        } else {
            zox_loge("Mouse has no Pointer child");
        }
    } else {
        zox_loge("[local_mouse] invalid in tooltip");
    }*/
    return e;
}
