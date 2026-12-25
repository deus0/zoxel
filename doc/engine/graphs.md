# Graphs (implementation)

The feature: [design/graphs.md](../design/graphs.md). Modules: [nodes.md](../modules/nodes.md),
[editor.md](../modules/editor.md).

## Running

- texture and vox graphs run as stacks: a graph compiled once into a list of steps (GraphStack on the graph, rebuilt
  when it's marked Dirty by an edit), run on a texture's or model's data with its variables read into a local array;
  pending generations drained within a frame budget (textures 2 ms, models 4 ms: a realm's 232 models about 1 ms each),
  the rest carried to the next frame; the stack systems run on the main thread in zoxp_spawn (no extra merges)
- a preview's run (the editor's graph view, tagged StackSnapshots) snapshots each step; other runs never do
- a step that works over several frames (wfc) stays a process step
- dialogue and quest graphs run node by node as processes (the node lifecycle), as they're talked through
- ui frames are texture masks (fill, outline, accent channels, shade in alpha), coloured in the ui shaders from
  FillColor and OutlineColor: a hover, a selection or a theme changes uniforms, not textures
- a 2D text's letters (MaskBackdrop, not 3D ones: their panels are behind them) sit on a backdrop of their outline colour at half alpha (ui_text_backdrop), drawn
  in the same pass (view.glsl zox_ui_masked); the look's alphas and colours are the game's style picks
  (gam/zoxel/colors/sys/colors.c)
- later option, if resize uploads ever show up: frame masks at a fixed small size, nine-sliced in the ui shaders (its
  vertical gradient moved into the shader), so a resize redraws nothing; one mask texture could then be shared by
  every frame of a style. Skipped for now: a resize is one stack draw (about 0.05 ms) and an upload
