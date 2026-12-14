# Menus and selection

## Menubar

Docked along the top, above the docks, over the canvas's other windows (a game's hud included: `menubar_layer`).
Clicking a menu opens its list; with one open, hovering another switches to it; a click elsewhere closes it.

![the Window menu, its open windows ticked](img/menubar.png)

| Menu | Items |
|---|---|
| File | Open (toggles Files), Save (not yet), Quit |
| New | Graph: an empty graph, opened and selected ([graphs](graphs.md#a-new-graph)) |
| Edit | Undo, Redo, Copy, Paste (not yet) |
| Window | Hierarchy, Inspector, Files, Profiler, FPS: toggles, ticked while open |
| Realm | Spawn Realm / Dispose Realm; Play, Pause, Stop (not yet) |

Made in `src/editor/eve/menubar.c` from the ui's `spawn_menubar`, `spawn_menubar_menu`, `spawn_menu_item`
([uis.md](../modules/uis.md#menubar)). Test: `editor_menubar`.

## Right click menus

A right click on an editor row can open a menu titled with what it's for, at the mouse, moved to fit in the canvas.
An item's click acts on it and closes the menu, as does a click anywhere else. Now: a graph's hierarchy row (open
graph, save graph). Other entities have none yet (saving them is for later: [todo](../todo/todo.md#editor)).

![a graph's hierarchy row, right clicked](img/context_menu.png)

Any ui can make one: `spawn_context_menu(world, canvas, player, title, target, items)`, then `spawn_menu_item` for
each item; an item's click finds its target with `context_menu_target(world, event.clicked)`. The menu is deleted the
frame after it closes. Test: `context_menu`.

The nodegraph window has its own right click menu, in its pan view ([graphs](graphs.md#editing)).

## Selection

The selected entity is the inspector's target. `editor_select(world, player, canvas, e)` selects e: the inspector
shows it (opening it if closed), the hierarchy opens if closed and keeps e's row highlighted and in view
(`HierarchyReveal`) until it's scrolled. `editor_open_graph` selects a graph and opens it in the nodegraph window.
A hierarchy row's click selects its entity the same way, without moving the list.
