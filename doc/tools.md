# Tools

Pictures of zoxel, made by the game itself. The engine's tools work on it too, from `zox/`:
`zox_game_name=zoxel bash bsh/tool.sh <name>` ([all of them](https://github.com/deus0/zox/blob/master/doc/engine/tools.md)).

## move_views: the body's moves

`bash bsh/move_views.sh` plays each move (walk, run, jump, punch, the sword's draw) and puts its frames side by side.

## view_dungeon: a real dungeon from inside

`bash bsh/view_dungeon.sh` (`zox_tst_seed=<n>` for one world) moves the player into the nearest generated
dungeon with stairs and looks up from the entrance room. If only shafts are available, the player drops in
through the nearest shaft. The tool saves `dungeon_view.png` and, when present, `dungeon_chest.png` under
`zox/tst/dungeon/dungeon_view/`. It logs the exit, the room, where the player stood and the voxels inside.
Tool `dungeon_view`
([src/world/tst/dungeons](../src/world/tst/dungeons/view.c)).

## view_voxel_trees: voxel trees in a grid

```bash
bash bsh/view_voxel_trees.sh                         # tree seeds 1 to 4, in realm 1's colours
bash bsh/view_voxel_trees.sh 6,1,4,3 --seed 2        # these, in realm 2's
```

Trees ([trees.md](https://github.com/deus0/zox/blob/master/doc/design/trees.md)) in a grid a cell a block, each labelled with its seed and its size in blocks (wide,
high, deep). Use it after a change to the tree's graph or to the limb nodes: look at the silhouette first.

- Writes `<realm>_trees.png` (up to 6 side by side, as big as each other), `_front.png` and `_corner.png` (the first by
  itself), and it swaying: `_sway.gif` and 8 frames of it in `_sway.png`; into `out/voxel_trees`, or `--out`
- Logs each one's voxels, vertices, octree and pieces. `--nobuild` for the last build
- The game does it with `--trees` ([src/trees/dbg](../src/trees/dbg/view.c)) and quits
