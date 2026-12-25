// an icon that's on (IconOn): little blocks march round its slot's edge, a few trains of them, each a light head and a tail
//  that fades, a block's step at a time. The icon itself stays clear
//  - in the colours of what's in the slot (its frame's style)
#define icon_shine_trains 2
#define icon_shine_blocks 5         // a train's
#define icon_shine_lap 2.6f         // seconds round

// where the nth block's place round a square is, from its middle: side across, count places along each side
static int2 icon_shine_place(int n, int count, int side, int block) {
    const int along = n % (count - 1), room = side - block;
    const int a = room * along / (count - 1) - room / 2, b = room / 2;
    switch (n / (count - 1)) {
        case 0: return (int2) { a, b };
        case 1: return (int2) { b, -a };
        case 2: return (int2) { -a, -b };
        default: return (int2) { -b, a };
    }
}

void icon_shine_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity frame = zox_get_parent(world, e);
        if (!zox_valid(frame) || !zox_has(frame, LayoutSize)) {
            continue;
        }
        const int side = zox_getv(frame, LayoutSize).x, block = int_max(4, 3 * ui_scale);
        const int count = int_max(4, side / block), places = (count - 1) * 4;
        const int step = (int) fmod(zox_current_time * places / icon_shine_lap, places);
        const entity style = zox_get_link(world, frame, ElementStyleLink);
        const byte styled = style && zox_has(style, SelectedFillColor) && zox_has(style, ActiveColor);
        const color hue = styled ? zox_getv(style, SelectedFillColor) : color_white, head = styled ? zox_getv(style, ActiveColor) : color_white;
        entity_array_d* blocks = zox_children_collect(world, e, zox_id(IconShine));
        for (int n = 0; n < icon_shine_trains * icon_shine_blocks; n++) {
            const int back = n % icon_shine_blocks;
            const int2 at = icon_shine_place((step + places - back + n / icon_shine_blocks * places / icon_shine_trains) % places, count, side, block);
            const float left = 1 - back / (float) icon_shine_blocks;
            color fill = color_mix(head, hue, left * left), edge = { hue.r / 4, hue.g / 4, hue.b / 4, 255 };
            fill.a = edge.a = (byte) (255 * left);
            if (n < (int) blocks->size) {
                zox_setv(blocks->data[n], LayoutPosition, at);
                zox_setv(blocks->data[n], FillColor, fill);
                zox_setv(blocks->data[n], OutlineColor, edge);
                continue;
            }
            const entity spawned = spawn_uic(world, prefab_element_frame, e, float2_half, at, int2_single(block), int2_single(block), fill, edge);
            zox_set_unique_name(spawned, "icon_shine");
            zox_setv(spawned, FrameCorner, 0);
            zox_setv(spawned, OutlineThickness, 1);
            if (!ui_is3D(world, e)) {
                zox_setv(spawned, Layer, zox_getv(e, Layer) + 3);
            }
            zox_add(spawned, IconShine);
        }
        dispose_entity_array_d(blocks);
    }
    zox_sys_on_end();
} zoxd_system(icon_shine_system);

// off again
void icon_shine_end_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity icon = zox_get_parent(world, e);
        if (zox_valid(icon) && !zox_has(icon, IconOn)) {
            zox_delete(e);
        }
    }
    zox_sys_on_end();
} zoxd_system(icon_shine_end_system);
