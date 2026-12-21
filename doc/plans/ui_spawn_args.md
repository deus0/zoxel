# UI spawns by arguments, not structs (approved, 2026-12-21)

UI spawn functions take plain arguments (entity prefab, entity parent, int2 position, int2 size, float2 anchor,
colours..), as `spawn_button`, `spawn_window` and `spawn_header` do. Lists (`SpawnList`, `SpawnListElement`) keep
their structs for their rows for now: an array of elements needs some record, to think through later.

## Done (2026-12-21)

1. close_button.c and toggle.c call `spawn_button`; `spawn_button_old` is gone. `spawn_close_button` dropped its
   canvas and layer (every caller passed 0)
2. `spawn_window_old`, `spawn_header_old` and `SpawnWindow2` are gone
3. `spawn_toggle` takes `spawn_button`'s arguments and its value; `spawn_slider` takes its prefabs, name, value,
   bounds and handle width (`SpawnSliderData` is gone); toggle_group, slider_drag, slider_track call them so
4. `spawn_list` takes prefab, parent, position, size and anchor for its own element and keeps `SpawnList` for its
   rows; `spawn_window_list_view` no longer takes the canvas
5. `set_element_spawn_data`, LayoutParentData, ElementSpawnData, SpawnButtonData, FrameTextureData and ElementSpawn
   are gone, and the unused structs built from them (SpawnButton, SpawnHeader, SpawnWindow, SpawnText, IconData,
   SpawnIcon, FrameData, SpawnFrame, SpawnWindowUsers)
6. Duplicates merged: `spawn_window_list_at` spawns its scrollview and list by `spawn_window_list_view`,
   `calculate_grid_window_size` calls `calculate_grid_size`

What the struct spawns did that the plain ones don't: `set_element_spawn_data` set a fragmenting parent, a Layer
from the struct (0 for every caller) and `WindowToTop` on the canvas when it was the parent (only tests spawned a
list straight on a canvas). The list keeps its fragmenting parent. An input row's text fit fell back to a canvas
width no caller passed (always 0), so it fits the list's width alone, as before.

## Left

- `render_disabled` becomes the Invisible tag added at spawn (doc/todo/refactors.md). No spawn struct carries it now:
  the list's rows set `render_disabled` in an ElementSpawnData nothing read, and `spawn_header_old` set Invisible
  from it; both are gone with the structs
- Now unused, kept for the user to decide: SpawnTextData, SpawnHeaderData, SpawnWindowData, SpawnWindowUsersData
  (with `calculate_grid_window_size`), the `zox_slider_type_*` defines, and the font thickness settings the struct
  spawns carried (`button_font_thickness_fill`, `button_font_thickness_outline`, `close_button_font_thickness`,
  `close_button_fonto_thickness`, `header_font_thickness`; text spawns never read them)
- Spawn structs in elements3, texts and glyphs with no use past their typedef: ParentData, Canvas3DData,
  PrefabData, SpawnDataPopup3, SpawnDataElement3, SpawnDataElementbar3D, SpawnGlyph (in a comment). Removed only if
  the user says
