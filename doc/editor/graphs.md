# Graphs

The nodegraph window shows a node graph ([nodes](../modules/nodes.md)): its nodes as panels, their links as lines,
its variables down the left. It floats over the game view; one at a time per canvas (opening another replaces it).

![a head model's graph: fill nodes linked from its start, each step's preview icon above](img/graph.png)

## Opening one

- the inspector's **open graph** row, on a graph or a node in one
- a graph's hierarchy row, right clicked: **open graph**
- New > Graph in the menubar: [a new graph](#a-new-graph)
- a `.graph` file clicked in Files: [saving and opening](#saving-and-opening)
- all graphs of a realm as an image: `bash bsh/tool.sh view_graph`

## Looking around

- right drag pans, the wheel zooms (it opens fitted to the window)
- laid out from the graph's starts: a column a step along, each node in the column it's first reached, past 8
  columns wrapping into bands
- a link to a NodeTrue node is green, to a NodeFalse node red
- a panel's click inspects its node
- a model graph shows a preview: the graph run on a model of its own, each node's step an icon above it (the clicked
  node's bigger)

## Editing

- a right click (let go without dragging) on empty space: the create menu
  - **+ variable**: a variable (a box's size, 8 a side)
  - **+ shape3** (and any kind a module registers with `add_node_kind`): a node where you clicked, not linked yet;
    a new graph's first node is its start
  - **save graph**, **open saved**: [saving and opening](#saving-and-opening)
  - **next seed**, **hide steps** (a model graph's preview): run it again on the next seed, fold its icons away
- wire: click an output pin (right edge) or a variable, then an input pin (left edge); a created node goes into the
  chain just before the node it feeds
- a value: click a variable, its value shows in a field under it; type (`12 12 12` for a size) and Enter, the
  preview runs again
- a right click on a node or variable: **delete**; a deleted node's chain closes up around it

The menu keeps its size at any zoom, and opens upward when you click in the view's lower half.

![the create menu](img/graph_menu.png) ![a variable's value typed in](img/graph_value.png)

## Sound graphs

Each node of a sound graph ([audio](../modules/audio.md#sound-graphs)) shows the sound as far as it: the whole second
in white, its shape close up in yellow.

- Point at a wave and a play symbol shows over it. Click it to play that node's sound, again to pause, again to go on.
- One plays at a time: another node's wave clicked plays in its place.
- An edit while one plays starts it again with the edit.
- The create menu has each kind of [sound node](../modules/audio.md#sound-graphs). A number's input takes a node's sound too.
- A step louder than full scale (an envelope for a cutoff) is shown and played at full scale.

## A new graph

New > Graph makes an empty graph named `graph 1`, `graph 2`, ...: in zoxel a model graph with a `size` variable
(models sets `node_graph_spawn_new`), else a plain one. It opens in the window and is selected (the inspector shows
it, its hierarchy row is highlighted).

## Saving and opening

- save: the window's menu **save graph**, or the graph's hierarchy row's right click **save graph**: writes
  `res/graphs/<its name>.graph`, over what was there
- open: a `.graph` in Files (`res/graphs/`), clicked: loads it as a new graph, opens and selects it; the window's
  **open saved** loads its graph's file into the window
- each open is a new graph: open a file twice and there are two

The file is text: each entity under the graph (nodes, pins, variables, shapes) with its prefab, parent, name, tags,
plain data components as hex bytes, and links to the others ([nodes.md](../modules/nodes.md)). Prefabs are named
without their spawn ids, so a file opens in any build. Components with hooks (arrays) aren't saved.

Tests: `nodegraph_view`, `nodegraph_layout`, `nodegraph_edit`, `nodegraph_values`, `nodegraph_sounds`, `nodegraph_save`,
`graph_files`.
A scripted playtest of it all with the mouse and keys, screenshots after each step: the tool `editor_playtest`.
