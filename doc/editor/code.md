# Editor code

[src/editor](../../src/editor), a module like any other ([coding standards](../engine/coding_standards.md)):

| Folder | Holds |
|---|---|
| `set/` | its look (colours, a GitHub dark theme), the open hierarchy list |
| `com/` | its tags: `HierarchyUI`, `InspectorUI`, `FileWindowUI`, `NodegraphUI`, `HierarchyReveal`, ... |
| `pre/` | its windows' prefabs |
| `fun/` | the inspector's rows (`component.c`: a row per id, by type), tooltips, files, the header icons, the theme |
| `ins/` | spawning the windows (`hierarchy.c`, `inspector.c`, `files.c`, `nodegraph/`, `music.c`, `profiler.c`), the menubar, `select.c` (`editor_select`, `editor_open_graph`) |
| `sys/` | filling the windows: the hierarchy's walk, the inspector's rows and live labels, files' entries |
| `dbg/` | the toggles (`toggle_hierarchy`, `toggle_inspector`, `toggle_files`), `music_view.c` (`--view-music`) |
| `eve/` | its keys, the menubar's items, right click menus, the theme applied |
| `tst/` | its tests |

What it uses from the ui: windows and docks ([uis.md](../modules/uis.md)), virtual lists, pan views (the nodegraph),
menus and `spawn_context_menu`, window search, fold arrows. A feature any window could use goes in the ui, the
editor only uses it.

The editor knows no game: what's in a graph comes from the modules that own it (`add_node_kind`,
`node_preview_spawn`, `node_graph_spawn_new`, set by models).

## Its look

`editor_theme` (fun/theme.c) colours a window or the menubar once its parts are spawned (`EditorThemeDirty`):
headers, bodies, scroll views, buttons, menus. Rows keep their own colours (an inspector row's is its type's). Header
icons are drawn as pixels in fun/icons.c.

## Tests

`bash bsh/tst.sh all --module editor`, one with `bash bsh/tst.sh <name>`. They run on the ui fixture's canvas (no
realm) except `editor_realm`. A scripted playtest of the graph editor in zoxel, `editor_playtest`, is a tool, in no
suite: `bash bsh/tst.sh editor_playtest`, then look at tst/models/editor_playtest/.

## Playing it

Play it, often ([playtest.md](../howto/playtest.md)): by hand (`make rund`, F1, then the keys), or from a shell
through the control pipe, no window needed:

```sh
bash bsh/tool.sh play start zedit
bash bsh/tool.sh play files "click 150 419" "wait 30"    # tst/play/files.png to look at
bash bsh/tool.sh play stop
```

## Screenshots

The pictures in these pages (`img/`) are play tool shots (460x460, 2-3x nearest neighbour with `magick -filter point
-resize`): zoxel for a world behind the windows, zedit for the menus (a game's hud draws over the menubar's lists:
[bugs](../todo/bugs.md)). Retake them when the look changes.
