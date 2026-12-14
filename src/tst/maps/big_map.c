// tst: big_map, the "Where Am I" map in a played game, panned and zoomed (maps sys/view.c, a pan view)
//  - the player spawned, its menu map opened: drawn round the player, its arrow in its middle (tst/big_map.bmp)
//  - dragged 40 pixels and zoomed out a step: drawn round a block off the player, at more blocks a texel, its arrow
//    moved off its middle the other way (tst/big_map_panned.bmp)
//  - a game test (the whole game): bash bsh/game_tests/run.sh big_map
static entity zox_tst_big_map_view, zox_tst_big_map_arrow;
static int2 zox_tst_big_map_at;
static int zox_tst_big_map_blocks;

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
        default:
            zox_tst_waiting = "the panned screenshot";
            return !zox_screenshot_request[0];
    }
    step++;
    frames = 0;
    return 0;
}

void zox_tst_big_map_check(ecs* world) {
    (void) world;
}
