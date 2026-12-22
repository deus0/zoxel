// The nodegraph window: a graph's nodes as panels and its links as lines, in a pan view (ui fun/pan.c: right drag
//  pans, the wheel zooms), its variables down the left
//  - opened from the inspector's "open graph" row on a nodegraph or a node in one (get_nodegraph_root)
//  - laid out from the graph's starts: a column a step along, each node once, in the column it's first reached,
//    wrapping into bands past 8 columns
//  - a panel's click inspects its node; a link to a NodeTrue node is green, to a NodeFalse red
//  - pins on its panels' edges (inputs left, outputs right) and wires to them: click an output or a variable, then an
//    input, to wire it (a created node goes in just before the node it feeds)
//  - a right click (released without dragging) opens a create menu: a variable, or a kind of node a module registered
//    (add_graph_node_kind); new and moved nodes retain their authored NodegraphPlace
//  - a model graph's preview (node_preview_spawn): run on a model of its own, each node's step an icon beneath it, the
//    clicked node's bigger; its menu has its next seed and folds the icons away
//  - a sound graph's: each node's wave, clicked it plays the sound as far as that node (wave.c)
//  - a right click on a node or variable: delete it; a variable clicked: its value to type in under it (Enter sets it)
//  - its menu saves the graph to res/graphs/<name>.graph (nodes/fun/save.c) and opens the saved one
//  - its parts: collect (the graph's nodes in columns), value (pins and values as text), layout (places and sizes),
//    edit (links and wires changed), elements (buttons, sockets and fields), wave (sounds), fill (it all drawn), window (opened,
//    fitted and redrawn), preview (its run), click (what a click does), menu
#define nodegraph_view_max 128
#define nodegraph_view_wrap 8           // columns a band
#define nodegraph_view_panel ((int2) { 120, 28 })
#define nodegraph_view_pin ((int2) { 76, 22 })
#define nodegraph_view_font 16
#define nodegraph_view_icon 80
#define nodegraph_result_icon 160
#define nodegraph_wave_size ((int2) { 200, 96 })
#define nodegraph_title_offset 24
#define nodegraph_pin_font 13
#define nodegraph_pin_step 28
static const color nodegraph_socket_color = { 210, 221, 239, 255 };     // an execution socket, the start's wires
static const color nodegraph_chosen_color = { 255, 211, 108, 255 };     // the socket it's wiring from
static const color nodegraph_execution_color = { 155, 174, 206, 255 };  // a node to its next
static const color nodegraph_variable_color = { 170, 150, 60, 255 };

void nodegraph_window_refresh(ecs* world, entity window);
void nodegraph_window_preview(ecs* world, entity window, entity graph, lint seed);
entity spawn_nodegraph_window(ecs* world, entity canvas, entity graph);
void button_event_nodegraph_node(ecs* world, ClickEventData event);
void button_event_nodegraph_pin(ecs* world, ClickEventData event);
void button_event_nodegraph_variable(ecs* world, ClickEventData event);
static void button_event_nodegraph_start(ecs* world, ClickEventData event);
static void button_event_nodegraph_execution(ecs* world, ClickEventData event);
static void button_event_nodegraph_enum(ecs* world, ClickEventData event);
static void button_event_nodegraph_property_toggle(ecs* world, ClickEventData event);
static void button_event_nodegraph_properties(ecs* world, ClickEventData event);
#include "collect.c"
#include "value.c"
#include "layout.c"
#include "edit.c"
#include "elements.c"
#include "wave.c"
#include "fill.c"
#include "preview.c"
#include "window.c"
#include "click.c"
#include "menu.c"
