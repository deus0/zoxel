# Nodes

Node graphs: a process walks from node to node. Dialogue and quests use them, and models are built with them.

[src/nodes](../../src/nodes)

## Where graphs are used

A rough map of the content built from graphs, to see what a change to nodes touches.

| Content | Graph | Built in | Run by |
|---|---|---|---|
| Quest giver dialogue | speech, has quest branches, Accept and Decline options, give and hand in actions | [quests/ins/dialogue.c](../../src/quests/ins/dialogue.c), [quests/ins/nodes.c](../../src/quests/ins/nodes.c), its lines in [gam/zoxel/story/sys/quests.c](../../gam/zoxel/story/sys/quests.c) | a dialogue process, talking to an npc ([controllers3/sys/dialogue_begin.c](../../src/controllers/controllers3/sys/dialogue_begin.c)) |
| Plain dialogue | a line of speech per node | [dialogues/ins/tree.c](../../src/dialogues/ins/tree.c) | the same |
| Body parts | head, chest, hips, limbs: size, colours, boxes, eyes | [parts/ins](../../src/parts/ins) (head.c, chest.c, hips.c, limb.c), from [gam/zoxel/characters/sys/body_parts.c](../../gam/zoxel/characters/sys/body_parts.c) | a model process per part ([parts/ins/realm.c](../../src/parts/ins/realm.c)) |
| Clothes | shirt and gear: shapes filled, hollowed, bevelled, painted | [parts/ins/clothes.c](../../src/parts/ins/clothes.c) | the same |
| Slimes | a coloured blob | [models/ins/slime.c](../../src/models/ins/slime.c), from [gam/zoxel/characters/sys/characters.c](../../gam/zoxel/characters/sys/characters.c) | `spawn_blueprint_models_materials`, a variant each |
| Critters (chooks, pengus) | size, wfc, mutate | [models/wfc/ins/node.c](../../src/models/wfc/ins/node.c), from gam/zoxel/characters/sys/characters.c | `spawn_blueprint_models`, 4 variants each |
| Food (cookies) | a cookie | [models/ins/cookie.c](../../src/models/ins/cookie.c), from [gam/zoxel/items/sys/food.c](../../gam/zoxel/items/sys/food.c) | `spawn_blueprint_models` |
| Gravity cube | panels, traces, leds, rune | [models/ins/block_blueprint.c](../../src/models/ins/block_blueprint.c), from [gam/zoxel/blocks/ins/gravity_cube.c](../../gam/zoxel/blocks/ins/gravity_cube.c) | `spawn_blueprint_animation`, a frame each, played by [vodes3/sys/animate.c](../../src/vodes/vodes3/sys/animate.c) |
| Blocks from blueprints | a block's model, its faces baked | models/ins/block_blueprint.c | `spawn_realm_block_blueprint` |
| Items (cookies) | spawn vox (its blueprint to a model variable), bake texture (the model to a texture variable, at its icon depth), spawn item (PinA model, PinB texture), consumable (its stat and value) | [items/consumables/ins/graph.c](../../src/items/consumables/ins/graph.c), from [gam/zoxel/items/sys/food.c](../../gam/zoxel/items/sys/food.c) | `item_graph_run`, its stack all at once as the realm's items step calls it (the item there that frame) |
| Models' icons (cookies, potions, coins, swords, body parts, gear) | clear, glow, model bake, shade, outline ([below](#model-icons)) | [meshing3/pre/model_icon.c](../../src/meshing/meshing3/pre/model_icon.c) | each icon's texture its stack, once its model is made ([textures/sys/draw.c](../../src/textures/sys/draw.c)) |
| The organ's base sound | oscillators and a mix ([audio.md](audio.md#sound-graphs)) | [sounds/ins/graph.c](../../src/sounds/ins/graph.c) | its stack, once a realm ([sounds/sys/graph.c](../../src/sounds/sys/graph.c)) |
| Generic models | a type's graph | [models/fun/nodegraph.c](../../src/models/fun/nodegraph.c) | a model process |

Icons of blueprint models (item icons) wait on their graphs: an icon is drawn once its model's `Generating` is gone. Each is a `NodeGraph` entity (models: `spawn_model_graph`, dialogues: `spawn_dialogue_tree_texts` and the quest
giver's, their graph tagged `Dialogue`).

## Pieces

| Entity | What it is |
|---|---|
| **node** | a step: a line of speech, a check (has quest?), an action (give quest) |
| **process** | walks a graph: it's at one node at a time (`NodeRun`) |

| Link | Kind | Means |
|---|---|---|
| `NodeLink` | many | a node to its next nodes (a branch has several), a process to its first node |
| `CurrentNodeLink` | one (exclusive) | the node a process is at |
| `NextNodeLink` | one (exclusive) | the node a process moves to next, chosen by a branch |
| `NodeGraphLink` | one (exclusive) | a process's graph |
| `VariableLink` | one (exclusive) | a process's own value to the graph variable it overrides |

## Graphs and variables

A **nodegraph** (`NodeGraph`, `spawn_nodegraph(world, parent, name)`) is a root for a graph: its nodes and variables
are its children, so deleting it deletes them. Its starts are its `NodeLink`s (`new_link_single_node(world, graph,
node)`), more than one for more ways in. `spawn_process(world, graph, start)` walks it from `start`, or its first start.

A **variable** is a named value: a `NodeVariable` child with a `ZoxName` and one generic value component from core
(`ByteValue`, `Byte3Value`, `IntValue`, `Int3Value`, `FloatValue`, `Float3Value`).

```c
const entity count = spawn_node_variable(world, graph, "count");  // the graph's default
zox_setv(count, IntValue, 0);   // into a local: zox_setv uses its entity more than once
...
// in a node's event, on its process
const entity v = node_variable(world, process, "count");          // its own value, else the graph's default
const int n = v ? zox_getv(v, IntValue) : 0;
const entity own = node_variable_write(world, process, "count");  // its own, made the first time
zox_setv(own, IntValue, n + 1);
```

- Graphs are shared and never written while running: `node_variable_write` takes a process (0 for a graph), and
  makes the process's own value only when it first writes, linked to the graph's with `VariableLink`. A process that
  only reads makes nothing. A stacked graph's run holder (a model) has its own the same way (`node_variable_own`)
- A value made in a system (deferred) is found from the next merge: write a variable once per node
- Its values are the process's children, deleted with it
- Names are found by a scan of the children: graphs have a few

To look at a graph: select it (or any node in it) in the editor's hierarchy, then the inspector's "open graph" row:
its nodes as panels with their pins, links and wires as lines, variables down the left, a pan view (right drag,
wheel). To edit it: right click (without dragging) for the create menu (a variable, or a kind a module registered with
`add_node_kind`, models' "shape3"), then click an output pin or a variable and an input pin to wire them; a created
node goes into the chain before the node it feeds (`insert_node_before`). A model graph shows each node's step as
an icon over it (a preview run, `node_preview_spawn`). Its menu saves the graph to res/graphs/<name>.graph and opens
the saved one (`save_nodegraph`, `load_nodegraph`: any module's nodes, their plain data components saved as bytes). A
graph's hierarchy row (or a node's in one) right clicked: open graph, save graph; a .graph clicked in Files loads and
opens it; New > Graph in the menubar makes an empty one (`tst graph_files`). A realm's graphs: `bash bsh/tool.sh
view_graph`.

`NodeLink` **must** be many. When it was exclusive, every branch kept only the last node linked to it,
so has quest always took its true path (`tst node_graphs` checks this).

## A process's life

```text
spawned (PreInitialize) → Initialize → node_start_system: current = its first node, Begin
→ the node does its thing
→ TriggerEnd → next_node_system: current = NextNodeLink, or the node's first NodeLink, Begin
→ ...
→ no next node: TriggerExit → the process is deleted
```

- `Begin` is added each time a process moves to a node, with that node current. **Hook node events on
  `Begin`**, i.e. `zox_on_add(my_event, [none] nodes.NodeRun, [none] core.Begin)`.
- Don't hook them on `Update`. An add event only fires when the tag wasn't already there, and a process
  dirtied again keeps its `Update`, so the event is missed.
- Something ends a node by adding `TriggerEnd` to the **process** (not the node, nodes are shared by every process).
  Speech waits for the player's next press. Checks and actions end themselves:
  `delay_event(world, &delayed_node_end, process, 0.05)`.

## Branches

A branch node links its choices, tagged `NodeTrue` and `NodeFalse`. Its event picks one and links it as
the process's `NextNodeLink`:

```c
entity has_quest = spawn_node_has_quest(world, quest);
zox_link(world, has_quest, NodeLink, offer);        // tagged NodeFalse
zox_link(world, has_quest, NodeLink, already_done); // tagged NodeTrue
```

With no choice made, a process still moves on, to one of the node's links. Don't rely on which: branch nodes
should always choose.

## Adding a node type

1. A tag for it, and a spawn function that instances `prefab_node` (or a prefab child of it) with the tag.
2. An event on `Begin` that checks the process's current node has your tag, does its work, and ends the
   node (or picks a branch with `NextNodeLink`).
3. A test: build a small graph in a test and walk it, like `tst node_graphs` or `tst quest_dialogue`.

## Model nodes

A model blueprint is a node graph run on a model: `spawn_blueprint_models(world, parent, graph, seed, name, depth,
variants)` makes a model group and runs one process per variant, each with its own seed, so every node runs on every
variant. Nodes go between the first (size) and the last (end): more nodes there are modifiers (colours, eyes).

| Node | Does |
|---|---|
| size | the variant's box, a seeded ratio of the blueprint's length (its process's "size" variable) |
| colors | adds seeded colours: any, a fixed `Color`, or in a hue, saturation and value range (`ColorHSV`: dark metal, neon) |
| fill / box / paint | an ellipsoid or box of a voxel, or paints solid voxels |
| fill shape | fills every box from its "shape" input, including unions and scaled outputs |
| shape | a create shape node: a box from its "position" and "size" inputs out of its "shape" output (wire a fill to it) |
| hollow | writes its outer shape to `MaskOctree` and cuts its linked inner shape; legacy nodes use `NodeThickness` |
| sprinkle / speckle | seeded dots on or in the surface |
| scatter | each voxel its "voxel" (PinA) by its "chance" (PinB, a percent), seeded by its run (a repeat's target: other voxels each round) |
| wfc | a new model from a source model's patches (wave function collapse), its source's colours |
| mutate | the model's colours by its seed: one hue turn for all, greys tint, each lighter or darker (`ColorMutation`) |
| traces | `Count` circuit traces of its voxel walked over the model's surface, seeded: straight runs turning a quarter, only where the surface stays facing the same way (eve/traces.c) |
| leds | lights of its voxel along the box's 12 edges, every `Count`'th, a step further each frame (`ModelFrame`): with `Count` frames they go round (eve/leds.c) |
| rune | a seeded 5 x 5 rune (a spine, arms, mirrored) of its voxel on the first solid voxel in from each face's middle, only on `ModelActive` frames (eve/rune.c) |
| end | marks the model built |

### Blocks from blueprints

`spawn_realm_block_blueprint(world, realm, graph, seed, name, color, dbg)` ([block_blueprint.c](../../src/models/ins/block_blueprint.c)):
a solid block whose model is a blueprint run at `block_depth`, seeded by its realm, its 6 faces baked from it once
it's done (`spawn_realm_block_baked_model`, its textures wait on `Generating`). The gravity cube's
(`spawn_model_nodegraph_gravity_cube`): a dark metal box in 3 x 3 panels, neon edges, a core glowing through a
framed window on each face, neon traces and lights, lights chasing round its edges and a rune lit on its core while
it's on, its colours and rune seeded, so each realm's is its own. It's a block vox playing its two animations (below), not
baked; `spawn_realm_block_blueprint` (baked faces) stays for the base blocks.
Sizes in eighths of the blueprint, so they halve exactly to a 16 model. The base blocks are to move to blueprints.
To look at it: `zox_tst_model=gravity zox_tst_seed=<seed> bash bsh/tst.sh model_views`; tst gravity_cube_model.

### Animations: a VoxAnimation of frames

`spawn_blueprint_animation(world, parent, graph, seed, name, depth, frames, fps, active)` (ins/models.c): one graph,
many outputs. It makes a `VoxAnimation` (a model group, `AnimationFps`) whose children are its frames, each the graph
run on one, all from the same seed, each with its `ModelFrame`; `active` tags them `ModelActive`. Nodes read them:
`leds` chase round by the frame, `rune` lights on `ModelActive` frames, the rest make the same voxels on each.

A block with animations (`ModelAnimated`, gam/zoxel/blocks/ins/gravity_cube.c) links one a state: its `ModelLink`
off, its `ActiveModelLink` while on in its chunk's `ActiveOctree`. It's a block vox; each placed one gets the tag
(vodes3 spawn) and `vode_animate_system` (vodes3/sys/animate.c) swaps its model and its mesh at its depth to its
state's animation's frame by the time (every one the same frame at once, one of each drawn at a time: the instance
renderer holds 64 meshes). A block vox's `BlockIndex` is its block's place in the realm's list (its voxel - 1).
To look at a frame: `zox_tst_model="gravity cube on" zox_tst_model_variant=<i> bash bsh/tst.sh model_views` (or
`off`). tst gravity_cube_model (the animations' frames), gravity_cube_vode (a placed one playing them).

### WFC (wave function collapse)

The [WFC submodule](../../src/models/wfc/_.c) contains both solvers and their graph nodes. The
[graph step](../../src/models/wfc/eve/step.c) adds `GenerateWfc` to the model, then the
[worker system](../../src/models/wfc/sys/worker.c) generates the voxels and clears the tag so the stack can resume.
The WFC blueprint is
`spawn_model_nodegraph_wfc(world, parent, source, rules, size_min, size_max, mutation)`: size, wfc, mutate (if
`mutation` isn't zero), end. Critters use a mutation of 60 degrees, 40 saturation and a fifth lighter or darker.

- the node: its "source" input the source model (wired to the graph's "source" variable, a `ValueLink`), `Shape3Size` the box (the source's, scaled by the size node), `WfcRules` (tst model_wfc_node)
- patches are 2 wide and 3 tall (`wfc_patch_size`): 3 a side keeps the details but only remakes a small source, 3 tall
  lets a leg see it goes on up
- rules (`wfc_rule_*`): air outside the box, the floor, mirrored on x, one piece, anchored (a patch near where it is
  in the source), shaped (favours the source's voxel at the same share of the box, its features collapsed first),
  feet (solid under the source's feet, the piece standing on them), features (keeps every rare voxel: eyes, a beak,
  a comb, anywhere near)
- variety over accuracy: the anchor's slack is 0.2 of the box (at 0.05 they kept close to the source, at 0.1 features
  were lost); the features rule, not a tight anchor, keeps a face
- a contradiction tries the next seed (24 tries), then less of the feet, then the source stretched to the box
- critters: 4 variants each of `chicken.vox` (chooks) and `mrpenguin.vox` (pengus) in every realm,
  `spawn_realm_critter_wfc` (gam/zoxel/characters/sys/characters.c). To look at them:
  `zox_tst_model=pengu zox_tst_model_variants=1 bash bsh/tst.sh model_views`
- each critter its own box range: pengus are never shorter than Mr Penguin (squashed, his face on top had no room)
- to do: a box much smaller than the source can end as the stretched source (no room for its features); a pengu can
  take up to a second a variant in a debug build (its tries lose a feature, then less of the feet is tried)

## Model icons

One texture graph draws every icon made from a model, each run with its icon's own values: `spawn_model_icon(world, vox,
size, face, glow)`, or `spawn_texture_from_vox(world, vox, size, face)` with no glow
([meshing3/ins/vox_texture.c](../../src/meshing/meshing3/ins/vox_texture.c)). Its nodes in order:

| Node | Inputs | Does |
|---|---|---|
| fill | color: clear | an empty texture |
| glow (`GlowNode`) | "glow": a colour, its alpha its strength (0, the default: none); radius: 1 reaches the sides | a soft round light behind |
| model bake (`ModelBakeNode`) | "model", "side" (a direction) | that side's voxels flat, a see through one mixed with the solid one behind it; each pixel's depth kept on the texture (`TextureDepth`: 0 nothing, 1 the side's first voxels) |
| shade (`ShadeNode`) | light 0.45, dark 0.5, rim 0.4 | lit from the top left by the depths' slopes, creases at a step's foot darker, the silhouette's edge brighter; only where there's a depth |
| outline (`OutlineNode`) | "outline", thickness: 1 | with no "fill" wired, a ring round the picture's depths |

- Quoted names are the graph's variables: `texture_stack_values` sets them from the icon's `ModelLink`, `VoxBakeSide`,
  `GlowColor` and `OutlineColor`
- A texture's rows go up as it's shown: its top left is its last row's first pixel
- Block faces aren't icons: `prefab_vox_texture` and `vox_texture_system` draw them plain, with the same voxel reading
  ([meshing3/fun/model_bake.c](../../src/meshing/meshing3/fun/model_bake.c))
- To look at them: `bash bsh/tst.sh model_icons` saves tst/models/model_icons/icons.bmp beside icons_plain.bmp

## Examples

- [src/quests/ins/dialogue.c](../../src/quests/ins/dialogue.c): the quest giver's dialogue, speech with
  has quest, has done, has handed in branches, an Accept or Decline choice, and give and hand in actions.
- a choice: option nodes (`spawn_node_option`, `DialogueOptionNode`, named by their label) after a speech line show
  as buttons on the dialogue's footer once it's typed out; picking one (`dialogue_choose`) sets the process's
  `NextNodeLink`, Next (with no choice made) takes the first.
- [src/quests/eve/has.c](../../src/quests/eve/has.c): a branch node's event.
- [src/quests/eve/action.c](../../src/quests/eve/action.c): an action node's event.
- [src/dialogues/sys/ui.c](../../src/dialogues/sys/ui.c): speech nodes shown in the dialogue window (only
  `SpeechNode`s, checks and actions aren't shown).

## Tests

| Test | Checks |
|---|---|
| `wfc` | outputs only use the source's voxels and patches (2, 3 and 2x3x2), seeded, and with every rule: a floor, mirrored, one piece on its feet |
| `node_graphs` | start, advance, branches keep their links, choosing a branch, the end, `Begin` once per node |
| `node_graph_starts` | a graph with two starts, a process from each walks its own way, deleting the graph deletes its nodes |
| `node_variables` | defaults read from the graph, a process's own value only once written, other processes and the graph unchanged, a graph can't be written, deleting cleans up |
| `node_variables_run` | nodes count in a variable as processes walk one graph: each reads 0 1 2 apart, one written 10 first reads 10 11 12, the graph unchanged after |
| `node_inputs` | inputs wired to a graph variable, to a node's output, or holding their own reference; a process's own value read first |
| `node_insert` | a node put in the chain before another, ownership following |
| `texture_shade` | glow, shade and outline on hand made depths: nothing drawn where there's no depth, lit top left, a step's foot darker, a rim |
| `model_icon` | a hand made model's icon: its depths, its see through voxel, waiting for its model, a glow round the same picture, the graph unchanged |
| `model_icons` | a cookie, coin, potion and sword's icons beside their plain sides, saved to look at |
| `node_repeat` | a repeat runs its target (off the chain, no step of its own) count times then the node after, its count a graph variable's |
| `quest_dialogue` | a quest giver: offer, already commanded, slay, reward and hand in, done |
