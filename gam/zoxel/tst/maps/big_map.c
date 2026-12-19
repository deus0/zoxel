// tool: big_map, pictures of the "Where Am I" map in a played game, panned, zoomed and widened; its checks run on the
//  maps module's fixture (tst menu_map: a pan view, panned and zoomed, its arrow, widened)
//  - the player spawned, its menu map opened: drawn round the player, its arrow in its middle (tst/big_map.bmp)
//  - dragged 40 pixels and zoomed out a step: drawn round a block off the player, at more blocks a texel, its arrow
//    moved off its middle the other way (tst/big_map_panned.bmp)
//  - its window widened by its right handle: its view fills its body, more texels across, each as many pixels as
//    before (more land shown, its blocks as big: tst/big_map_resized.bmp)
//  - run: bash bsh/tst.sh big_map
static entity zox_tst_big_map_view, zox_tst_big_map_arrow;
static int2 zox_tst_big_map_at;
static int zox_tst_big_map_blocks;
static entity zox_tst_big_map_window, zox_tst_big_map_handle;
static int2 zox_tst_big_map_texels;
static int zox_tst_big_map_width;
static float zox_tst_big_map_pixels;

byte zox_tst_big_map_ready(ecs* world) {
    static int step, frames;
    zox_tst_progress(step);
    frames++;
    switch (step) {
        case 0: {
            if (!zox_tst_player_spawn_ready(world)) {
                return 0;
            }
            spawn_player_menu_map(world, dbg_player);
            break;
        }
        case 1: {
            zox_tst_waiting = "the big map drawn";
            const entity canvas = zox_get_link(world, dbg_player, CanvasLink);
            const entity map = zox_get_child_by_id(world, canvas, zox_id(MenuMap));
            zox_tst_big_map_window = map;
            const entity body = map ? zox_get_child_by_id(world, map, zox_id(WindowBody)) : 0;
            zox_tst_big_map_view = body ? zox_get_child_by_id(world, body, zox_id(MapView)) : 0;
            zox_tst_big_map_arrow = body ? zox_get_child_by_id(world, body, zox_id(MapArrow)) : 0;
            if (!zox_tst_big_map_view || !zox_tst_big_map_arrow || !zox_has(zox_tst_big_map_view, MapDrawnBlocks) ||
                frames < 30) {
                return 0;
            }
            zox_tst_check(zox_has(zox_tst_big_map_view, ListPannable), "the big map's view isn't a pan view");
            zox_tst_big_map_at = zox_getv(zox_tst_big_map_view, MapDrawnAt);
            zox_tst_big_map_blocks = zox_getv(zox_tst_big_map_view, MapDrawnBlocks);
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("big_map.bmp"));
            break;
        }
        case 2:
            zox_tst_waiting = "the screenshot, then a drag and a zoom";
            if (zox_screenshot_request[0]) {
                return 0;
            }
            pan_view_pan(world, zox_tst_big_map_view, (int2) { -40, 0 });     // dragged left: shows what's right
            pan_view_zoom(world, zox_tst_big_map_view, -1, int2_zero);
            break;
        case 3: {
            zox_tst_waiting = "the big map redrawn panned and zoomed";
            const int blocks = zox_getv(zox_tst_big_map_view, MapDrawnBlocks);
            if (blocks == zox_tst_big_map_blocks || frames < 10) {
                return 0;
            }
            zox_tst_check(blocks > zox_tst_big_map_blocks, "zoomed out it's [%i] blocks a texel, not more than [%i]",
                blocks, zox_tst_big_map_blocks);
            zox_tst_check(!int2_equals(zox_getv(zox_tst_big_map_view, MapDrawnAt), zox_tst_big_map_at),
                "panned it's still drawn round the player's block");
            zox_tst_check(zox_getv(zox_tst_big_map_arrow, LayoutPosition).x < 0,
                "panned to the right, the player's arrow is at [%i], not left of the middle",
                zox_getv(zox_tst_big_map_arrow, LayoutPosition).x);
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("big_map_panned.bmp"));
            break;
        }
        case 4: {
            zox_tst_waiting = "the panned screenshot, then the map widened by its right handle";
            int count;
            zox_tst_big_map_handle = zox_tst_window_resize_handle(world, zox_tst_big_map_window, (float2) { 1, 0.5f }, &count);
            if (zox_screenshot_request[0] || !zox_tst_big_map_handle) {
                return 0;
            }
            zox_tst_big_map_texels = zox_getv(zox_tst_big_map_view, TextureSize);
            zox_tst_big_map_pixels = zox_getv(zox_tst_big_map_view, LayoutSize).x / (float) zox_tst_big_map_texels.x;
            zox_tst_big_map_width = zox_getv(zox_tst_big_map_window, LayoutSize).x;
            zox_setv(zox_tst_big_map_handle, DraggingDelta, ((int2) { 120, 0 }));
            zox_setv(zox_tst_big_map_handle, DraggableState, 1);
            break;
        }
        case 5:
            zox_tst_waiting = "the map window widened";
            if (zox_getv(zox_tst_big_map_window, LayoutSize).x == zox_tst_big_map_width) {
                return 0;
            }
            zox_setv(zox_tst_big_map_handle, DraggableState, 0);
            zox_setv(zox_tst_big_map_handle, DraggingDelta, int2_zero);
            break;
        case 6: {
            zox_tst_waiting = "the widened map redrawn, more texels across";
            const int2 texels = zox_getv(zox_tst_big_map_view, TextureSize);
            if (texels.x <= zox_tst_big_map_texels.x || frames < 10) {
                return 0;
            }
            const int2 view = zox_getv(zox_tst_big_map_view, LayoutSize);
            const float pixels = view.x / (float) texels.x;
            zox_tst_check(fabsf(pixels - zox_tst_big_map_pixels) < 0.25f && texels.y == zox_tst_big_map_texels.y,
                "widened its [%ix%i] texels are [%.2f] pixels a texel on a [%ix%i] view, not [%.2f] from [%ix%i]", texels.x,
                texels.y, pixels, view.x, view.y, zox_tst_big_map_pixels, zox_tst_big_map_texels.x, zox_tst_big_map_texels.y);
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("big_map_resized.bmp"));
            break;
        }
        default:
            zox_tst_waiting = "the resized screenshot";
            return !zox_screenshot_request[0];
    }
    step++;
    frames = 0;
    return 0;
}

void zox_tst_big_map_check(ecs* world) {
    (void) world;
}
