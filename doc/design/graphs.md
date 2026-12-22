# Graphs

Node graphs are how the game is made: what is generated (textures, vox models, bodies) and what is said and done
(dialogues, quests) are graphs, built and tuned in the editor, by design work as much as by code.

## Making

- one graph per thing made (a frame texture, a block model, a glyph): a blueprint, its variables (colours, sizes,
  shapes, a seed) giving each its variety; no copies of a graph per style
- graphs combine: a node can take other models in (a multi wfc node: a head model and a chicken make chicken heads)
- every generated texture and vox model comes from a graph
- choices are nodes: a dialogue offers its replies (accept or decline a quest) and follows the one chosen
- making things is quick: a window's textures or a new model appear at once, not over seconds

## The editor

- graphs are designed in the editor: placed, linked, their variables tuned, the result previewed as it changes
- the editor manages creation work: which graphs exist, what uses them, what each makes

What a node is: [nodes.md](nodes.md). How graphs run: [engine/graphs.md](../engine/graphs.md).
