# Nodegraphs: graph entities, variables, an editor view

Goal: custom nodegraph variables that are easy to set up, a graph entity to own them, and an editor view of a graph
(its nodes and links). Pins exist in the data (section 5); in the view they come with editing. See [modules/nodes.md](../modules/nodes.md) for how graphs run now and
[howto/nodes.md](../howto/nodes.md) for the node types.

## Checklist

### 1. A graph entity (done)
- [x] `NodeGraph` tag, `prefab_nodegraph`, `spawn_nodegraph(world, parent, name)` (nodes/fun/graph.c): the graph's
  root, its nodes and variables its children
- [x] Its starts: `NodeLink` (many) on the graph, `new_link_single_node(world, graph, node)`. More than one start:
  each is a way in (dialogue's greeting vs a quest's hand in, a model's base vs an animation frame)
- [x] `spawn_process(world, graph, start)` (start 0: the graph's first): `NodeGraphLink` to its graph, `NodeLink` its start
- [x] Callers moved over: every model graph (spawn_model_graph) and every dialogue (spawn_dialogue_tree_texts, the quest
  giver's: their graph tagged `Dialogue`, `QuestDialogue`, linked to its quest); a bare first node still runs

### 2. Generic value components (core, done)
- [x] In `src/_/com`: `ByteValue`, `Byte3Value`, `IntValue`, `Int3Value`, `FloatValue`, `Float3Value`
- On demand: more value types as variables need them (`ColorValue`, `LintValue`; a reference is `ValueLink`); no union or type byte:
  the component is the type
- Not the settings' components: `SettingByte`, `SettingInt` are named for settings, too narrow for node variables.
  The pattern is the same (children with a `ZoxName`), so later settings could move onto the generic ones, not
  part of this plan

### 3. Graph variables (done)
- [x] `NodeVariable` tag: a child with a `ZoxName` and one value component. `spawn_node_variable(world, graph, name)`,
  then `zox_setv` its value: the graph's default
- [x] Immutable while running: `node_variable_write` takes a process (a graph gets 0 and an error), so a run never
  writes its graph; tst node_variables_run checks the graph after a run

### 4. Process values: only what's written (done)
- [x] No copies: a process has its own value only once it writes one, a child of the process linked to the graph's
  variable (`VariableLink`)
- [x] `node_variable(world, process, name)`: the entity to read, the process's own value or the graph's default (0
  for neither); `zox_getv` it by its type. One getter for every type, no typed helpers
- [x] `node_variable_write(world, process, name)`: the process's own, made the first time; `zox_setv` it
- [x] A caller writes a process's values (a seed, a size) before it begins: the run's inputs
- [x] Deleted with the process; a process that only reads makes nothing
- Made in a system (deferred), a value is found from the next merge: write a variable once per node

### 5. Nodes reading variables
- [x] A node's function reads by name (`node_variable(world, process, "size")`) or by its pins (below)
- [x] First users: the size node writes the process's "size" (`ModelSize` gone); shapes are node inputs, a create
  shape node's output wires to a fill (models.md "Node architecture", tst model_shape_node)
- [x] `Seed`, `ModelFrame` stay components: both are already per process (the process's seed, its model's frame), so
  variables would add nothing; a graph that wants one exposed wires a variable as it would any input
- [x] Pins (the user's, Unreal's ref variables): `NodeInput` (wired by `VariableLink` to a graph variable or a node's
  `NodeOutput`, or its own value / `ValueLink` reference), `node_input`, `node_output_write`, `wire_node_input`
  (tst node_inputs); the model nodes read their shapes by them

### 6. UI: pan views (done, ui/elements2 fun/pan.c)
- [x] Not a new element: `ListPannable` on a freeform list (`ListFreeform`, whose children the layout already offsets by
  `ListScrollX` / `ListScrollY`, as the parts menu's body diagram): `make_list_pannable(world, list)`
- [x] Right drag pans (`PanDraggerLink` the zevice while held), the wheel zooms about the pointer in steps
  (`pan_zooms`: 0.25 to 3), `pan_view_set_zoom` zooms to fit
- [x] Zoom scales everything (the user's pick): positions, sizes, lines and fitted texts (`TextFit`: its font refits),
  from their zoom 1 places (`PanBase`, `PanFontSize`, kept the first time each is placed: spawn at zoom 1, then
  `pan_view_apply`)
- [x] No scrollbars on one (they clamped its scroll to its contents), all its children drawn and its `Mask` clips them
- [x] Test `pan_view` (ui module): a right drag moves it by the mouse's move, a notch zooms 1.5 keeping the point
  under the pointer, the panel, its text and a line scaled, the zoom stops at its last step
- [x] Gamepad: with the selection in one, the right stick pans it, LT and RT zoom (navigation_pan_view_system, `pan_view_stick`, tst pan_view_stick)
- [x] The big map (the menu map, the user's pick): its view is a pan view; one texture, it reads its scroll and zoom
  itself (`map_view_look`: its middle, blocks a texel and texels, zoomed in fewer bigger texels), its arrow and markers
  placed where it drew them (`map_view_pixel`); the minimap stays on its player (tst map_look, map_pan; game test
  big_map: in a played game, panned and zoomed, screenshots tst/big_map/)
- Later, outside this plan: the editor's texture viewer on a pan view (doc/plans/editor.md, inspector data windows)

### 7. Editor: the graph view (first pass done: view only, editor/ins/nodegraph.c)
- [x] The inspector's first row on a `NodeGraph` or a node, "open graph", opens the Nodegraph window
  (`get_nodegraph_root`: its `NodeGraph`, else its topmost node, so unmoved graphs open too)
- [x] A window over the game view (not docked; a tab once docks stack), its list a pan view, zoomed to fit (no less
  than half) and centred
- [x] A panel per node (its `ZoxName`, else its name: model nodes are named by type, models/ins/node.c), laid out from
  the starts: a column a step along, each node once; clicking one inspects it
- [x] Links as lines (geometry/lines2): to a `NodeTrue` green, to a `NodeFalse` red. Element lines now draw at their
  layer's ui depth (they were under a window's body)
- [x] Variables down the left: name and value
- [x] Test `nodegraph_view` (editor module): opened by clicking the inspector row, 4 node panels, 1 variable, 3 lines
  (one green), zoomed out to fit, a right drag moves the panels, clicking a panel inspects its node; saves
  tst/nodegraph_view/nodegraph_view.bmp to look at
- [x] Tool `view_graph` (`bash bsh/tool.sh view_graph`): a zoxel realm's biggest graph (or `zox_tst_graph=<root
  name>`) in the window, to tst/graph_view/graph_view.bmp
- [x] Long chains (a shirt's 43 boxes) wrap into bands of 8 columns (tst nodegraph_layout)
- [x] Speech nodes show their speech, quest nodes what they do (their `ZoxName`, set where they spawn)

### 8. Second pass: editing (the user's, 2026-12-12)
The UX: right click the graph for a create menu (create → shape3), then click pins to hook a node's output to a fill
node's "shape" input. Tight code: the editor knows pins and graphs, not models.
- [x] Pin buttons on node panels: inputs down a panel's left edge, outputs its right, named by role; wires as lines
  (an output's or a variable's to the inputs wired to it)
- [x] Click to wire: an output pin or a variable panel picks the source (outlined), an input pin wires to it; a node
  not in the execution chain yet goes in just before the node it feeds (`insert_node_before`, nodes module)
- [x] A right click (released without dragging; dragging pans, the view's `RightClick`) opens a menu at the pointer: create a
  variable (a Byte3Value, 8 a side), or a node of a kind a module registered (`add_node_kind`: models' "shape3")
- [x] Created, unlinked nodes shown in a column before the starts until wired
- [x] Tests: node_insert (nodes), nodegraph_edit (editor: right click, create, wire by clicks, a test kind; saves
  tst/nodegraph_edit/nodegraph_edit.bmp)
- [x] Played in the game (game test editor_playtest: zoxel's head blueprint, F1 to free the mouse, the inspector's
  open graph, a right click's shape3, the view dragged to reach the head's first fill, wired by clicks; screenshots
  tst/editor_playtest/). It found: a process spawned late in a frame (a click's) never started (its PreInitialize gone
  before the update: now a pending NodeStart); a created node sat off screen (now where the right click was,
  NodegraphPlace, saved with the graph); in the free camera a right press over ui toggled mouse look (now the ui's);
  paused, the pause menu covers the graph window (use F1, the free camera). Played further (2026-12-13): a value
  erased by backspaces, typed and Enter, the shape node deleted from its right click menu, every panel labelled; it
  found Enter pausing the game as it submitted (keys are a focused field's now), the title over the header's buttons (the window
  laid out again once they're there), the value field's text not zooming
- [x] A variable's value in place: click it, its value field under it, typed and Enter (any value type; the preview
  runs again) (tst nodegraph_values)
- [x] Delete: a right click on a node or a variable, "delete" (a node leaves the chain, `remove_node`) (tst
  nodegraph_values, node_remove)
- [x] Saving graphs (option (a), my pick while the user was away, in its own commits to undo if they choose (b)):
  `save_nodegraph` / `load_nodegraph` (nodes/fun/save.c) write a graph and everything under it as text, each entity's
  prefab, parent, name, tags, plain data components (bytes in hex: any module's node data, no code of its own) and
  links to the others; the editor's menu "save graph" writes res/graphs/<name>.graph, "open saved" loads it into a new
  window (tst node_save, model_graph_save: a loaded model graph makes the same model, nodegraph_save)
- Saved layout: nothing to save while the layout's automatic; once panels can be dragged their places save as any
  component does
- [x] A preview run (`add_node_preview`: models' `spawn_model_preview`, textures' `spawn_texture_preview`): a graph run on
  a model or texture of its own tagged `StackSnapshots`; as its stack finishes each step its voxels and colours (or
  pixels) are copied to a `NodeSnapshot` (`SnapshotOfLink` its node) with an icon (`TextureLink`). Runs without the
  tag never snapshot (tst model_snapshots, texture_snapshots); the graph stays unchanged
- [x] The editor's window runs one on opening a model graph and after each edit, then draws each node's step as an
  icon over its panel once they're baked (polled while it's open); other graphs (dialogues) get none
- [x] Test `model_snapshots` (models): colors, a box, the end: 3 snapshots, empty after colors, 8 x 8 x 8 after the box
  and at the end, each with an icon
- [x] The clicked node's step drawn three times bigger; the menu's "next seed" runs the preview again from the next
  seed (a variant: the seed is what makes them differ); "hide steps" / "show steps" folds the icons (tst graph_preview,
  editor and models in the game build; saves tst/graph_preview/graph_preview.bmp)
- Later, if a still icon isn't enough: a turnable view of a step (a render frame)

## Tests (src/nodes/tst, small fixtures: a graph built in the test, test-only node types)

| Test | Checks |
|---|---|
| `node_graph_starts` (done) | a graph with two starts, a process from each walks its own way, deleting the graph deletes its nodes |
| `node_variables` (done) | defaults read from the graph and nothing made, a write makes the process's own once, other processes and the graph unchanged, a graph can't be written, deleting cleans up |
| `node_variables_run` (done) | a counting node in a 3 node graph, 3 processes at once: each reads 0 1 2 apart, one written 10 before it begins reads 10 11 12, the graph unchanged after |
| `model_snapshots` (models, done) | a step's snapshot is the model as that node left it, see 9 |
| `pan_view` (ui, done) | see 6 |
| `nodegraph_view` (editor, done) | see 7 |

Then models: `model_nodes` and `gravity_cube_model` keep passing as each model node moves to variables.

## Open
- Variable names as text (`ZoxName`) and found by name: fine for a few, a hashed id later if it shows in profiles
- Types checked where? A node's input expects a component; reading one with the wrong component logs an error.
  Pin types do it properly later
- Saving graphs (a file per graph: nodes, links, variables) once the editor edits them, with doc/plans/saves.md
