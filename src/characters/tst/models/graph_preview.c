// tst: graph_preview, a model graph's preview in the editor's nodegraph window (editor and models, so in the game)
//  - colors, a box 8 a side, the end, opened: a step icon under the box and the end, once baked (the colors draw nothing: none)
//  - the box's panel clicked: its icon twice the other's
//  - the menu's "next seed": the preview run again from seed 667 (a new preview)
//  - the menu's "hide steps": no icons
//  - saves tst/graph_preview.bmp (the box selected) to look at
static entity zox_tst_graph_preview_graph;

static int zox_tst_graph_preview_icons(ecs* world, entity list, int* biggest) {
    entity_array_d* icons = zox_children_collect(world, list, zox_id(NodegraphStepIcon));
    const int count = icons->size;
    *biggest = 0;
    for (int i = 0; i < count; i++) {
        // its zoom 1 size once placed (PanBase), else as spawned
        const entity icon = icons->data[i];
        const int side = zox_has(icon, PanBase) ? zox_getv(icon, PanBase).z : zox_getv(icon, LayoutSize).x;
        *biggest = int_max(*biggest, side);
    }
    dispose_entity_array_d(icons);
    return count;
}

static entity zox_tst_graph_preview_item(ecs* world, entity list, byte kind) {
    entity_array_d* items = zox_children_collect(world, list, zox_id(NodegraphMenuKind));
    entity item = 0;
    for (size_t i = 0; i < items->size && !item; i++) {
        item = zox_getv(items->data[i], NodegraphMenuKind) == kind ? items->data[i] : 0;
    }
    dispose_entity_array_d(items);
    return item;
}

byte zox_tst_graph_preview_ready(ecs* world) {
    static entity canvas, window, list, box, preview;
    static int step, frames;
    zox_tst_progress(step);
    frames++;
    int biggest = 0;
    switch (step) {
        case 0: {
            canvas = get_editor_canvas(world);
            if (!canvas || !zox_valid(prefab_node_model)) {
                return 0;
            }
            const entity colors = spawn_node_model_colors(world, color_white, 1);
            box = spawn_node_model_at(world, prefab_node_model, zox_id(ModelBoxNode), byte3_zero, byte3_single(8), 1);
            const entity end = spawn_node_model_end(world);
            new_link_single_node(world, colors, box);
            new_link_single_node(world, box, end);
            zox_tst_graph_preview_graph = spawn_model_graph(world, 0, "tst_preview", colors);
            window = spawn_nodegraph_window(world, canvas, zox_tst_graph_preview_graph);
            break;
        }
        case 1:
            zox_tst_waiting = "an icon for each step that draws";
            list = window ? get_editor_window_list(world, window) : 0;
            if (!list || zox_tst_graph_preview_icons(world, list, &biggest) != 2 || biggest == 0) {
                return 0;
            }
            preview = zox_get_link(world, window, NodegraphPreviewLink);
            on_element_clicked(world, dbg_player, zox_tst_nodegraph_view_panel(world, list, box));
            break;
        case 2:
            zox_tst_waiting = "the box's step drawn bigger";
            // and its labels spawned (a redraw's texts make their glyphs a few frames on)
            if (frames < 12 || zox_tst_graph_preview_icons(world, list, &biggest) != 2 || biggest < nodegraph_view_icon * 2) {
                return 0;
            }
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("graph_preview.bmp"));
            break;
        case 3:
            zox_tst_waiting = "the screenshot, then the menu";
            if (zox_screenshot_request[0]) {
                return 0;
            }
            nodegraph_view_menu(world, list, dbg_player, (int2) { 0, -200 });
            break;
        case 4: {
            zox_tst_waiting = "next seed clicked";
            const entity item = zox_tst_graph_preview_item(world, list, nodegraph_menu_seed);
            if (!item || frames < 3) {
                return 0;
            }
            on_element_clicked(world, dbg_player, item);
            break;
        }
        case 5: {
            // and redrawn with its steps once they're baked: it has its result then (that redraw closes a menu opened
            //  before it)
            zox_tst_waiting = "the preview run again from the next seed, its steps drawn";
            const entity next = zox_get_link(world, window, NodegraphPreviewLink);
            if (!next || next == preview || !zox_get_link(world, next, TextureLink) || frames < 3 ||
                zox_getv(window, NodegraphRedraw) || zox_tst_graph_preview_icons(world, list, &biggest) != 2)
            {
                return 0;
            }
            zox_tst_check(zox_getv(window, NodegraphPreviewSeed) == 667, "the next seed is [%li], not 667",
                (long) zox_getv(window, NodegraphPreviewSeed));
            zox_tst_check(zox_getv(next, Seed) == 667, "the new preview's model isn't seeded 667");
            nodegraph_view_menu(world, list, dbg_player, (int2) { 0, -200 });
            break;
        }
        case 6: {
            zox_tst_waiting = "hide steps clicked";
            const entity item = zox_tst_graph_preview_item(world, list, nodegraph_menu_steps);
            if (!item || frames < 3) {
                return 0;
            }
            on_element_clicked(world, dbg_player, item);
            break;
        }
        default:
            zox_tst_waiting = "the steps hidden";
            return frames > 4 && zox_has(window, NodegraphStepsHidden) && !zox_tst_graph_preview_icons(world, list, &biggest);
    }
    step++;
    frames = 0;
    return 0;
}

void zox_tst_graph_preview_check(ecs* world) {
    if (zox_valid(zox_tst_graph_preview_graph)) {
        zox_delete(zox_tst_graph_preview_graph);
    }
}
