# UI spawns by arguments, not structs (proposal, 2026-12-21)

UI spawn functions take plain arguments (entity prefab, entity parent, int2 position, int2 size, float2 anchor,
colours..), as `spawn_button`, `spawn_window` and `spawn_header` already do. The struct versions (`*_old`) and the
spawn structs they pass go once nothing calls them. Lists (`SpawnList`, `SpawnListElement`, 96 uses) keep their
structs for now: an array of elements needs some record, to think through later.

## Now

| Struct | Live uses | Taken by |
|---|---|---|
| LayoutParentData (e, position, size) | 44 | every *_old spawn below, the canvas only to raise a window (WindowToTop) |
| ElementSpawnData (prefab, position, size, anchor, render_disabled, layer..) | 28 | the same |
| SpawnTextData | 12 | spawn_button_old, spawn_toggle, spawn_header_old, list.c |
| SpawnButtonData | 9 | spawn_button_old, spawn_toggle, list.c |
| FrameTextureData, ElementSpawn | 6, 1 | element_spawn.c |

Callers of the struct functions:
- `spawn_button_old`: toggle.c, close_button.c
- `spawn_header_old`: window.c (spawn_window_old)
- `spawn_window_old`: none
- `set_element_spawn_data` (marked OBSOLETE): button.c, list.c, header.c, window.c
- `spawn_toggle` (structs): list.c, tst toggle_group
- `spawn_slider` (structs): list.c, tst slider_drag, slider_track
- `spawn_list` (structs): windows/ins/list.c twice, tsts list_layout, scroll_mask, virtual_list, hidden_row

## Steps

1. close_button.c and toggle.c call `spawn_button`; `spawn_button_old` goes
2. `spawn_window_old` and `spawn_header_old` go (no callers once 1 is done)
3. `spawn_toggle` and `spawn_slider` take arguments (prefab, parent, text, position, size, anchor, colours, value);
   their tests updated
4. `spawn_list` takes arguments for its own element (prefab, parent, position, size, anchor) and keeps `SpawnList`
   for its rows
5. `set_element_spawn_data`, LayoutParentData, ElementSpawnData, SpawnButtonData, FrameTextureData, ElementSpawn
   go; SpawnTextData stays while lists use it
6. `render_disabled` in the spawn structs becomes the Invisible tag added at spawn (doc/todo/refactors.md, In progress)

Each step its own commit, tested by the ui tests it touches (toggle_group, slider_drag, slider_track, list_layout,
scroll_mask, virtual_list, hidden_row) and a menu play test.

## Also

Spawn structs in elements3, texts and glyphs with no use past their typedef: ParentData, Canvas3DData, PrefabData,
SpawnDataPopup3, SpawnText, SpawnDataElement3, SpawnDataElementbar3D, SpawnGlyph. Removed only if the user says.
