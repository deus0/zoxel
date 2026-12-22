
// List and tab visibility can change Invisible independently of whether the overlay is active.
void set_icon_overlay_visible(ecs* world, entity overlay, byte shown) {
    zox_set_tag(overlay, Invisible, !shown);
    zox_setv(overlay, Alpha, shown ? 1 : 0);
}

entity2 spawn_icon(
    ecs* world,
    entity prefab,
    entity parent,
    int2 position,
    int2 size,
    color fill,
    color outline,
    byte index)
{
    entity e = spawn_uic(
        world,
        prefab,
        parent,
        float2_half,
        position,
        size,
        size,
        fill,
        outline);
    zox_name("icon");
    zox_setv(e, IconIndex, index);
    // add the overlay
    int2 icon_overlay_position = int2_zero;
    int2 icon_overlay_size = size;
    // Icons Overlay
    entity overlay = spawn_uic(
        world,
        prefab_element_frame,
        e,
        float2_half,
        icon_overlay_position,
        icon_overlay_size,
        icon_overlay_size,
        style_fill(world, zox_id(IconOverlay)),
        style_outline(world, zox_id(IconOverlay)));
    zox_set_unique_name(overlay, "icon_overlay");
    zox_add(overlay, IconOverlay);
    set_icon_overlay_visible(world, overlay, 0);
    zox_setv(overlay, Scale1, 1);
    zox_setv(overlay, LocalScale1, 1.2f);
    return (entity2) {
        e,
        overlay
    };
}
