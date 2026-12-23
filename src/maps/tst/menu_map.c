// tst: menu_map, the big "Where Am I" map (spawn_map with MenuMap): a pan view that pans, zooms and widens
//  - the ui fixture's canvas, map_pixel's land (four hand filled tunks, a player and its character), no game; at the
//    menu map's widest zoom (10: 84 blocks across, ~3 pixels a texel, as a game's)
//  - spawned: its view a pan view (map_initialize_system), drawn round the player, its arrow (map_arrow_system)
//  - dragged 40 pixels and zoomed out a step (pan_view_pan, pan_view_zoom): drawn round a block off the player at
//    more blocks a texel, its arrow moved left of the middle (it shows what's right of the player)
//  - its window widened by its right handle: more texels across, each as many pixels as before (more land shown, its
//    blocks as big)
//  - run: bash bsh/tst.sh menu_map
static entity zox_tst_mm_window, zox_tst_mm_view, zox_tst_mm_arrow, zox_tst_mm_handle;
static int2 zox_tst_mm_at, zox_tst_mm_texels;
static int zox_tst_mm_blocks, zox_tst_mm_width, zox_tst_mm_arrow_x;
static float zox_tst_mm_pixels;

static byte zox_tst_menu_map_ready(ecs* world) {
    static int step, frames;
    zox_tst_progress(step);
    frames++;
    switch (step) {
        case 0: {
            zox_tst_waiting = "the fixture canvas";
            const entity canvas = zox_tst_ui_fixture_canvas(world);
            if (!canvas) {
                return 0;
            }
            const entity player = zox_tst_mp_land(world);
            zox_tst_mm_window = spawn_map(world, canvas, player, zox_tst_mp_terrain, 10, 1, "Where Am I", float2_centre,
                int2_single(120 * ui_scale));
            zox_add(zox_tst_mm_window, MenuMap);
            break;
        }
        case 1: {
            zox_tst_waiting = "the big map drawn, its arrow on it";
            const entity body = zox_get_child_by_id(world, zox_tst_mm_window, zox_id(WindowBody));
            zox_tst_mm_view = body ? zox_get_child_by_id(world, body, zox_id(MapView)) : 0;
            zox_tst_mm_arrow = body ? zox_get_child_by_id(world, body, zox_id(MapArrow)) : 0;
            if (!zox_tst_mm_view || !zox_tst_mm_arrow || !zox_has(zox_tst_mm_view, MapDrawnBlocks)) {
                return 0;
            }
            zox_tst_check(zox_has(zox_tst_mm_view, ListPannable), "the big map's view isn't a pan view");
            zox_tst_mm_at = zox_getv(zox_tst_mm_view, MapDrawnAt);
            zox_tst_mm_blocks = zox_getv(zox_tst_mm_view, MapDrawnBlocks);
            zox_tst_mm_arrow_x = zox_getv(zox_tst_mm_arrow, LayoutPosition).x;
            pan_view_pan(world, zox_tst_mm_view, (int2) { -40, 0 });     // dragged left: shows what's right
            // its header's - then + then - (spawned in that order): a step out in all
            const entity header = zox_get_child_by_id(world, zox_tst_mm_window, zox_id(Header));
            entity buttons[2];
            const int found = zox_get_children_by_id(world, header, buttons, 2, zox_id(MapZoomButton));
            zox_tst_check(found == 2, "the big map's header has [%i] zoom buttons", found);
            for (int i = 0; i < 3 && found == 2; i++) {
                const entity button = buttons[i % 2];
                const float zoom = zox_getv(zox_tst_mm_view, ListZoom);
                zox_getv(button, ClickEvent)(world, (ClickEventData) { .clicked = button });
                const float now = zox_getv(zox_tst_mm_view, ListZoom);
                zox_tst_check(i % 2 ? now > zoom : now < zoom, "zoom button [%i] took the zoom from [%f] to [%f]", i % 2, zoom, now);
            }
            break;
        }
        case 2: {
            zox_tst_waiting = "the big map redrawn panned and zoomed, its arrow moved";
            const int blocks = zox_getv(zox_tst_mm_view, MapDrawnBlocks);
            const int arrow_x = zox_getv(zox_tst_mm_arrow, LayoutPosition).x;
            if (blocks == zox_tst_mm_blocks || (arrow_x == zox_tst_mm_arrow_x && frames < 60)) {
                return 0;
            }
            zox_tst_check(blocks > zox_tst_mm_blocks, "zoomed out it's [%i] blocks a texel, not more than [%i]",
                blocks, zox_tst_mm_blocks);
            zox_tst_check(!int2_equals(zox_getv(zox_tst_mm_view, MapDrawnAt), zox_tst_mm_at),
                "panned it's still drawn round the player's block");
            zox_tst_check(arrow_x < 0, "panned to the right, the player's arrow is at [%i], not left of the middle", arrow_x);
            break;
        }
        case 3: {
            zox_tst_waiting = "the map widened by its right handle";
            int count;
            zox_tst_mm_handle = zox_tst_window_resize_handle(world, zox_tst_mm_window, (float2) { 1, 0.5f }, &count);
            if (!zox_tst_mm_handle) {
                return 0;
            }
            zox_tst_mm_texels = zox_getv(zox_tst_mm_view, TextureSize);
            zox_tst_mm_pixels = zox_getv(zox_tst_mm_view, LayoutSize).x / (float) zox_tst_mm_texels.x;
            zox_tst_mm_width = zox_getv(zox_tst_mm_window, LayoutSize).x;
            zox_setv(zox_tst_mm_handle, DraggingDelta, ((int2) { 120, 0 }));
            zox_setv(zox_tst_mm_handle, DraggableState, 1);
            break;
        }
        case 4:
            zox_tst_waiting = "the map window widened";
            if (zox_getv(zox_tst_mm_window, LayoutSize).x == zox_tst_mm_width) {
                return 0;
            }
            zox_setv(zox_tst_mm_handle, DraggableState, 0);
            zox_setv(zox_tst_mm_handle, DraggingDelta, int2_zero);
            break;
        default: {
            zox_tst_waiting = "the widened map redrawn, more texels across";
            return zox_getv(zox_tst_mm_view, TextureSize).x > zox_tst_mm_texels.x;
        }
    }
    step++;
    frames = 0;
    return 0;
}

static void zox_tst_menu_map_check(ecs* world) {
    const int2 texels = zox_getv(zox_tst_mm_view, TextureSize);
    const int2 view = zox_getv(zox_tst_mm_view, LayoutSize);
    const float pixels = view.x / (float) texels.x;
    zox_tst_check(fabsf(pixels - zox_tst_mm_pixels) < 0.25f && texels.y == zox_tst_mm_texels.y,
        "widened its [%ix%i] texels are [%.2f] pixels a texel on a [%ix%i] view, not [%.2f] from [%ix%i]", texels.x,
        texels.y, pixels, view.x, view.y, zox_tst_mm_pixels, zox_tst_mm_texels.x, zox_tst_mm_texels.y);
    zox_tst_ui_fixture_check(world);
}
