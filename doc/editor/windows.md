# Editor windows

Each is a window of rows (window > scrollview > list > rows). The hierarchy's is a virtual list: only the shown rows
exist, refilled as it scrolls. Every window's header has a search (a text field and a type: name or tag) that filters
its rows.

## Hierarchy

The entity tree: the scene's roots, each row an entity's label (its name, else its flecs name).

- a click inspects the row's entity (the [inspector](#inspector) opens if it's closed) and highlights the row
- a fold arrow on a row with children unfolds or folds them; the list keeps its scroll as rows come and go
- its header's **p** shows prefabs too
- search: name (a row's label) or tag (any of its ids' names); a search looks through folded rows too
- a right click on a graph's row (or a node's in one): a menu, [open graph and save graph](graphs.md#saving-and-opening)
- the selected entity's row is highlighted; selected by New > Graph or Files, it's kept in view until you scroll
  ([selection](menus.md#selection))

It refreshes once a frame when entities spawn into a shown part of the tree. Tests: `hierarchy_fold`,
`hierarchy_big`, `hierarchy_spawned`, `hierarchy_prefabs`, `hierarchy_roots`, `hierarchy_search`,
`hierarchy_slots_hidden`.

## Inspector

One entity: a row for its name, its parent, its children, then a row per id (component, tag, pair).

- a component's row shows its value, kept up to date while it's open
- rows are coloured (subtly) by their component's type; hovering one shows a tooltip with its name and type, and the
  entities a children or entity component holds
- a click on an entity component (a link) inspects the entity it points at
- on a graph, or a node in one: an **open graph** row first, opening the [nodegraph window](graphs.md)
- on a music, or a note of one: an **open music** row first, opening the [music editor](music.md)
- search: name (a row's text) or tag (a component row's component name)
- `inspect_entity(world, e)` points an open inspector at e (debug spawners use it)

Values can't be edited here yet ([plans](../plans/editor.md#3-editing)). Tests: `editor`, `inspector_shrink`,
`inspector_tooltip`, `inspector_search`.

## Files

One folder at a time: `..` first, then folders, then files, by name. It opens on the resources and save folders.

- a folder's click opens it
- a file's click adds a row with its name, size and extension
- a `.graph` file's click also loads it and opens it in the [nodegraph window](graphs.md#saving-and-opening)
- search: name, or tag (its extension)
- past the list's capacity, a `More entries...` row

Tests: `file_window`, `file_window_resources`, `files_move`, `files_search`, `graph_files`.

## Fps, profiler and debug label

- **fps** (Z): each player's frame rate, top right; the only editor ui in release builds
- **profiler** (X): frame times as a graph
- **debug label** (C): a label a module sets with `set_prefab_debug_label`
