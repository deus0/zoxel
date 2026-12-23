// tst: editor_playtest, the nodegraph editor played on zoxel's own data by the fake mouse, as a player would use it
//  - a game: the player spawned in a generated realm, its "head" blueprint (a model graph) inspected
//  - F1: the free camera, as a player frees the mouse to use the editor's windows (playing, the mouse turns the
//    camera; paused, the pause menu covers the graph window)
//  - the inspector's "open graph" row clicked: the window, the head's nodes and pins, each step's icon
//  - a right click on the view, "+ shape3" clicked: a create shape node, before the starts
//  - its "shape" output pin clicked, then the head's first fill node's "shape" input pin: wired, the shape node now
//    in the head's chain just before that fill, the preview run again
//  - the size variable's panel clicked, its value field clicked, erased by backspaces, "12 12 12" typed and Enter: the
//    head's size 12, the preview run again
//  - a right click on the shape node, "delete": gone, the fill back in the chain, its input unwired
//  - every node panel labelled once drawn (zoomed out to fit, then redrawn as edits land)
//  - screenshots tst/models/editor_playtest/ (open, wired, edited, deleted) to look at
//  - a game test: bash bsh/game_tests/run.sh editor_playtest
static entity zox_tst_editor_playtest_head;

// clicks e by the fake mouse over a few frames: 1 once clicked
static byte zox_tst_nodegraph_edit_click(ecs* world, entity canvas, entity e, int* phase) {
    int2 point;
    if (!e || !zox_tst_ui_pointer_position(world, canvas, e, &point)) {
        return 0;
    }
    if (*phase == 0) {
        zox_tst_mouse(point, 0);
        if (zox_tst_mouse_target(world, dbg_player) == e) {
            *phase = 1;
        }
        return 0;
    }
    if (*phase == 1) {
        zox_tst_mouse(point, 1);
        *phase = 2;
        return 0;
    }
    const entity pointer = zox_tst_mouse_pointer(world, dbg_player);
    if (zox_tst_mouse_target(world, dbg_player) != e) {
        zox_tst_mouse(point, 0);
        *phase = 0;
        return 0;
    }
    if (!pointer || zox_getv(pointer, ClickingEntity) != e) {
        return 0;
    }
    zox_tst_mouse(point, 0);
    *phase = 0;
    return 1;
}

// the realm's first graph named name
static entity zox_tst_editor_playtest_graph(ecs* world, entity realm, const char* name) {
    static entity graphs[1024];
    const uint count = zox_get_children_by_id_recursive(world, realm, graphs, 1024, zox_id(NodeGraph), 0);
    for (uint i = 0; i < count; i++) {
        if (zox_has(graphs[i], ZoxName) && !strcmp(zox_get(graphs[i], ZoxName)->value, name)) {
            return graphs[i];
        }
    }
    return 0;
}

// e in view: if it's outside list's middle third, list right dragged by the fake mouse to bring it to the middle, as a
//  player pans to reach it; 1 once it's in
static byte zox_tst_editor_playtest_reach(ecs* world, entity canvas, entity list, entity e, int* drag) {
    static int2 from, to;
    int2 at, middle;
    if (!e || !zox_tst_ui_pointer_position(world, canvas, e, &at) || !zox_tst_ui_pointer_position(world, canvas, list, &middle)) {
        return 0;
    }
    const int third = zox_getv(list, LayoutSize).x / 3;
    if (*drag == 0) {
        if (abs(at.x - middle.x) < third / 2 && abs(at.y - middle.y) < third / 2) {
            return 1;
        }
        from = int2_add(middle, (int2) { 0, -third });  // between the panels' rows
        to = int2_add(from, int2_sub(middle, at));
        zox_tst_mouse_right(from, 1);
        (*drag)++;
        return 0;
    }
    if (*drag < 4) {
        zox_tst_mouse_right(from, 1);
    } else if (*drag < 8) {
        zox_tst_mouse_right(to, 1);
    } else {
        zox_tst_mouse_right(to, 0);
    }
    if (++(*drag) > 12) {
        *drag = 0;      // looked again next frame: dragged in, or another drag
    }
    return 0;
}

// the first fill node in graph's chain
static entity zox_tst_editor_playtest_fill(ecs* world, entity graph) {
    for (entity node = zox_get_link(world, graph, NodeLink); zox_valid(node); node = zox_get_link(world, node, NodeLink)) {
        if (zox_has(node, ModelFillNode)) {
            return node;
        }
    }
    return 0;
}

// the view's panels whose label has no glyphs (unreadable), of its node panels (counted in panels)
static int zox_tst_editor_playtest_blank(ecs* world, entity list, int* panels) {
    entity children[512];
    const uint count = zox_get_children(world, list, children, 512);
    int blank = 0;
    *panels = 0;
    for (uint i = 0; i < count; i++) {
        const entity target = zox_has(children[i], Target) ? zox_getv(children[i], Target) : 0;
        if (!zox_valid(target) || !zox_has(target, Node) ||
            zox_getv(children[i], ClickEvent) != &button_event_nodegraph_node) {
            continue;
        }
        (*panels)++;
        const entity text = zox_get_child_by_id(world, children[i], zox_id(Text));
        blank += !text || !zox_get_children_count_by_id(world, text, zox_id(Glyph));
    }
    return blank;
}

byte zox_tst_editor_playtest_ready(ecs* world) {
    static entity canvas, window, list, row, shape, out, in, fill, preview, f1, keyboard, size, field, item;
    static int step, frames, phase, drag;
    static byte clicked;
    zox_tst_progress(step);
    frames++;
    switch (step) {
        case 0: {
            if (!zox_tst_player_spawn_ready(world)) {
                return 0;
            }
            canvas = get_editor_canvas(world);
            const entity character = zox_tst_player_character(world);
            const entity realm = zox_valid(character) ? zox_get_link(world, character, RealmLink) : 0;
            zox_tst_editor_playtest_head = zox_tst_editor_playtest_graph(world, realm, "head");
            if (!canvas || !zox_tst_editor_playtest_head) {
                zox_tst_check(0, "no head blueprint in the realm, or no editor canvas");
                return 1;
            }
            fill = zox_tst_editor_playtest_fill(world, zox_tst_editor_playtest_head);
            zox_tst_check(fill, "the head has no fill node");
            if (!fill) {
                return 1;
            }
            in = find_node_pin(world, fill, zox_id(NodeInput), zox_id(PinShape));
            spawn_inspector(world, canvas, dbg_player, zox_tst_editor_playtest_head);
            keyboard = zox_get_child_by_id(world, dbg_player, zox_id(Keyboard));
            size = find_node_variable(world, zox_tst_editor_playtest_head, "size");
            zox_tst_check(size, "the head has no size variable");
            f1 = keyboard ? keyboard_get_key(world, keyboard, zox_key_F1) : 0;
            zox_tst_check(f1, "the player has no F1 key");
            if (!f1) {
                return 1;
            }
            break;
        }
        case 1:
            // a click on nothing first, as a player's first input wakes their mouse and keyboard (no device used yet,
            //  the pointer hit nothing), then F1: the free camera, the mouse free with the game going on (paused,
            //  the pause menu covered the graph window)
            zox_tst_waiting = "a click to wake the devices, then F1 to free the camera and the mouse";
            if (!clicked) {
                clicked = zox_tst_ui_click_at((int2) { 8, 8 }, &phase);
                frames = 0;
                return 0;
            }
            keyboard_set_key(world, f1, frames == 2);
            if (frames < 6 || zox_tst_mouse_lock(world, dbg_player) != 0) {
                return 0;
            }
            break;
        case 2:
            zox_tst_waiting = "the inspector's open graph row clicked";
            row = zox_tst_nodegraph_view_open_row(world, canvas);
            if (!row || frames < 8 || !zox_tst_nodegraph_edit_click(world, canvas, row, &phase)) {
                return 0;
            }
            break;
        case 3: {
            zox_tst_waiting = "the head's window, its pins and step icons";
            window = get_canvas_nodegraph_window(world, canvas);
            list = window ? get_editor_window_list(world, window) : 0;
            entity children[512];
            const uint count = list ? zox_get_children(world, list, children, 512) : 0;
            int icons = 0;
            for (uint i = 0; i < count; i++) {
                icons += zox_has(children[i], NodegraphStepIcon);
            }
            // drawn again once its icons bake, placed at its zoom the frame after: a few frames on
            static int drawn;
            drawn = icons ? drawn + 1 : 0;
            if (drawn < 10 || frames < 20 || !zox_tst_nodegraph_view_panel(world, list, in)) {
                return 0;
            }
            preview = zox_get_link(world, window, NodegraphPreviewLink);
            int panels;
            const int blank = zox_tst_editor_playtest_blank(world, list, &panels);
            zox_tst_check(!blank, "[%i] of [%i] node panels have no label, zoom [%.2f]", blank, panels,
                zox_getv(list, ListZoom));
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("editor_playtest_open.bmp"));
            break;
        }
        case 4: {
            zox_tst_waiting = "the screenshot, then a right click on the view";
            if (zox_screenshot_request[0]) {
                return 0;
            }
            static int2 empty;
            if (frames == 1) {
                int2 middle;
                if (!zox_tst_ui_pointer_position(world, canvas, list, &middle)) {
                    frames = 0;
                    return 0;
                }
                empty = int2_add(middle, (int2) { 0, -60 });
            }
            if (frames < 4) {
                zox_tst_mouse_right(empty, 1);
                return 0;
            }
            zox_tst_mouse_right(empty, 0);
            if (frames < 6) {
                return 0;
            }
            break;
        }
        case 5:
            zox_tst_waiting = "+ shape3 clicked";
            if (frames < 8 || !zox_tst_nodegraph_edit_click(world, canvas, zox_tst_nodegraph_edit_item(world, list, "shape3"),
                &phase)) {
                return 0;
            }
            break;
        case 6: {
            zox_tst_waiting = "the shape node's out pin clicked";
            entity nodes[64];
            const uint count = zox_get_children_by_id(world, zox_tst_editor_playtest_head, nodes, 64, zox_id(Node));
            shape = 0;
            for (uint i = 0; i < count; i++) {
                if (zox_has(nodes[i], ModelShapeNode)) {
                    shape = nodes[i];
                }
            }
            out = shape ? find_node_pin(world, shape, zox_id(NodeOutput), zox_id(PinShape)) : 0;
            if (!out || frames < 8 || !zox_tst_nodegraph_edit_click(world, canvas, zox_tst_nodegraph_view_panel(world, list, out),
                &phase)) {
                return 0;
            }
            break;
        }
        case 7:
            zox_tst_waiting = "the fill's shape pin dragged into view and clicked";
            if (zox_get_link(world, in, VariableLink) == out) {
                zox_tst_mouse_end();
                phase = 0;
                break;
            }
            if (zox_get_link(world, window, NodegraphSourceLink) != out || frames < 8 ||
                !zox_tst_editor_playtest_reach(world, canvas, list, zox_tst_nodegraph_view_panel(world, list, in), &drag) ||
                !zox_tst_nodegraph_edit_click(world, canvas, zox_tst_nodegraph_view_panel(world, list, in), &phase)) {
                return 0;
            }
            break;
        case 8:
            zox_tst_waiting = "wired, the preview run again and drawn";
            if (zox_get_link(world, in, VariableLink) != out || zox_get_link(world, window, NodegraphPreviewLink) == preview ||
                frames < 30) {
                return 0;
            }
            zox_tst_check(zox_get_parent(world, fill) == shape && zox_get_link(world, shape, NodeLink) == fill,
                "the shape node isn't in the head's chain just before the fill");
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("editor_playtest_wired.bmp"));
            break;
        case 9:
            // the size variable's panel clicked (dragged into view first): chosen, its value field under it
            zox_tst_waiting = "the wired screenshot, then the size variable's panel dragged into view and clicked";
            if (zox_screenshot_request[0] || !size || frames < 8 ||
                !zox_tst_editor_playtest_reach(world, canvas, list, zox_tst_nodegraph_view_panel(world, list, size), &drag) ||
                !zox_tst_nodegraph_edit_click(world, canvas, zox_tst_nodegraph_view_panel(world, list, size), &phase)) {
                return 0;
            }
            break;
        case 10:
            zox_tst_waiting = "size's value field clicked, focused";
            field = zox_tst_nodegraph_values_field(world, list, size);
            if (!field || frames < 8 || (input_field_focus != field && !zox_tst_nodegraph_edit_click(world, canvas, field, &phase))) {
                return 0;
            }
            if (input_field_focus != field) {
                frames = 8;
                return 0;
            }
            break;
        case 11: {
            // its value erased a backspace a press, as a player would
            zox_tst_waiting = "size's value erased by backspaces";
            char* text = input_field_value(world, field);
            const byte empty = !text[0];
            free(text);
            const entity backspace = keyboard_get_key(world, keyboard, zox_key_backspace);
            keyboard_set_key(world, backspace, !empty && frames % 2);
            if (!empty) {
                return 0;
            }
            add_text_typed("12 12 12");
            break;
        }
        case 12: {
            zox_tst_waiting = "12 12 12 typed, then Enter";
            const entity enter = keyboard_get_key(world, keyboard, zox_key_enter);
            if (zox_text_typed[0] || frames < 4) {
                return 0;
            }
            keyboard_set_key(world, enter, frames < 6);
            if (frames < 8) {
                return 0;
            }
            break;
        }
        case 13: {
            zox_tst_waiting = "size set to 12 12 12, the preview run again and drawn";
            entity children[512];
            const uint count = zox_get_children(world, list, children, 512);
            int icons = 0;
            for (uint i = 0; i < count; i++) {
                icons += zox_has(children[i], NodegraphStepIcon);
            }
            static int drawn;
            drawn = icons ? drawn + 1 : 0;
            if (!byte3_equals(zox_getv(size, Byte3Value), byte3_single(12)) || zox_get_link(world, window, NodegraphPreviewLink) == preview) {
                if (frames > 120) {
                    char* text = input_field_value(world, field);
                    zox_tst_check(0, "size is [%ix%ix%i], its field reads [%s]", zox_getv(size, Byte3Value).x,
                        zox_getv(size, Byte3Value).y, zox_getv(size, Byte3Value).z, text);
                    free(text);
                    return 1;
                }
                drawn = 0;
                return 0;
            }
            if (drawn < 10) {
                return 0;
            }
            int panels;
            const int blank = zox_tst_editor_playtest_blank(world, list, &panels);
            zox_tst_check(!blank, "edited: [%i] of [%i] node panels have no label", blank, panels);
            preview = zox_get_link(world, window, NodegraphPreviewLink);
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("editor_playtest_edited.bmp"));
            break;
        }
        case 14: {
            // a right click on the shape node's panel: its menu
            zox_tst_waiting = "the edited screenshot, then a right click on the shape node";
            static int2 at;
            if (zox_screenshot_request[0]) {
                frames = 0;
                return 0;
            }
            const entity panel = zox_tst_nodegraph_view_panel(world, list, shape);
            if (frames == 1 && (!zox_tst_editor_playtest_reach(world, canvas, list, panel, &drag) ||
                !zox_tst_ui_pointer_position(world, canvas, panel, &at))) {
                frames = 0;
                return 0;
            }
            zox_tst_mouse_right(at, frames < 4);
            if (frames < 6) {
                return 0;
            }
            break;
        }
        case 15: {
            zox_tst_waiting = "delete shape3 clicked";
            entity children[512];
            const uint count = zox_get_children(world, list, children, 512);
            item = 0;
            for (uint i = 0; i < count; i++) {
                if (zox_has(children[i], NodegraphMenuKind) && zox_getv(children[i], NodegraphMenuKind) == nodegraph_menu_delete) {
                    item = children[i];
                }
            }
            if (!item || frames < 8 || !zox_tst_nodegraph_edit_click(world, canvas, item, &phase)) {
                return 0;
            }
            zox_tst_check(zox_getv(item, Target) == shape, "the delete item isn't the shape node's");
            break;
        }
        case 16:
            zox_tst_waiting = "the shape node deleted, the fill back in the chain, drawn";
            if (zox_valid(shape) || zox_get_link(world, window, NodegraphPreviewLink) == preview || frames < 30) {
                return 0;
            }
            zox_tst_check(zox_tst_editor_playtest_fill(world, zox_tst_editor_playtest_head) == fill,
                "the head's first fill isn't in its chain after the shape node's deleted");
            zox_tst_check(!zox_get_link(world, in, VariableLink), "the fill's shape input is still wired to a deleted node");
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("editor_playtest_deleted.bmp"));
            break;
        default:
            zox_tst_waiting = "the deleted screenshot";
            return !zox_screenshot_request[0];
    }
    step++;
    frames = 0;
    return 0;
}

void zox_tst_editor_playtest_check(ecs* world) {
    (void) world;
    zox_tst_mouse_end();
}
