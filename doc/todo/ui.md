# UI
UI, map, inputs, editor: features to do, by module. The near queue is in [next.md](next.md).

## UI and Huds
- xr: the options window is too big in view, its close button hard to reach; sized to the view (2026-12-16)
- Sliders: on integers they snap to them on release, and show their points with little arrows
- The ui scale setting on uis already open but the options menu (it opens again as its slider is let go)
- Textures from blueprints, as models are: frames, icons and others as nodes, for reuse
- A slider's text at depth 5 while sliding
- A float Size2 on ui elements, for mesh resizing
- Pause: a blacked out screen that blocks clicks on other uis and closes the game uis; game uis behind a blur
- Game uis in the realm's colours, so play feels apart from the main menu
- Button highlights: their own HighlightColor and outline colour, lerped to, not just brightness
- A smaller close button: a square with a circle pattern, an icon instead of the X
- Glyphs for keys and buttons
- Loading screen: a cancel button (queued: loading-cancel), what the realm is doing (queued: loading-realm-stage)
- The game log ([logs.md](../modules/logs.md)), to decide or do (2026-12-24):
  - only kills, items, levels and quests come up on screen, every hit stays in the window (a big fight pushes the rest out)
  - a kill and its xp as one line, a warmer colour for damage taken
  - lines for accepted quests, items given (shops, chests), damage over time as one line when it ends
  - a line wider than its row wraps in the window, a phone's letters larger, saved with the character
  - tried with a gamepad, in vr and in split screen
- An item's quantity label as the icon's child, held by the mouse too
- A selected icon's frame outline updated; a selected text option's glyph colours
- A label under the stats panel: the selected block or npc (queued: selected-label)
- A generated mouse cursor texture (an arrow)
- Simpler ui code (2026-12-25), found moving the pals window to the shared slot grid:
  - two flags for a changed size: only `Dirty` lays a window's insides out again (`window_layout_event`), `LayoutSizeDirty`
    just makes its mesh again. The second alone on a window and its grid keeps its old columns, nothing says why. To be
    `LayoutSizeDirty` for windows too, as it's their layout's size that changed; `Dirty` is read with the tag
    it's matched with (`Text` + `Dirty`: that text's made again), for what has one thing to go dirty; a window has more (its
    size, its layer). `window_layout` adds `LayoutSizeDirty` to its own window, so mind it doesn't lay itself out for ever
  - a slot grid's size counts a gap between its rows (`calculate_grid_size`), `grid_system` places them without one: a
    strip's left empty under them (the inventory's too; the pals window passes no gap). Both should read the same spacing
- Windows: a maximize button on the map's header, a resize grabber at the corner

## Widgets
What the audit found that needs a yes: [ui_audit.md](../plans/ui_audit.md) (2026-12-23)

## Map
- Markers on the map and minimap (players, npcs by kind and quest givers' ! and ? are in: maps/ins/npc_marker.c):
	- outlines so they're seen (in, each style its own colour and width, tst map_npc_markers)
- A mask round the map
- Only changed pieces update, not the whole map; the map texture apart (spawned with the map, a tunk's child,
  disabled while its ui is closed, updated as its chunks change)
- Zoomed out to the whole continent ([design](../design/map.md), later the cube and space): its land and
  sea from the continent's own maps (LandMap, a cell a region), as only the tunks round you are loaded; its territories and towns over it once it has them (2026-12-23)
- Fog of war: chunks the player explored; a region's explored share, and its name
- Opening the map fades it in from the player, a piece at a time
- Town names over towns: they have names now (ZoxName, 2026-12-23), the map doesn't show them

## Inputs
- A player's target window: the last one selected
- Button mapping: a module the player systems read actions from, and an options tab binding each key to an input
  slot
- Gamepads:
	- the tooltip at the screen's top right when the finger is off the ui
	- vibration, a rumble when hit
	- RB and LB switch between the game menu's uis
	- navigating the options menu scrolls it down
- Touchscreen: the jump button held (ClickingEvent, not ClickEvent), active while held
- Input prompts for new characters (less than a day old), by device, i.e. "X to Talk" at the bottom right

## Editor
- Inspector groups: labelled sections (name, parent, children, components, tags, pairs), children foldable;
  later components grouped by their module
- File window grid view: folders and files as icon tiles in a grid (like most file viewers), a toggle with the list
  view it has now
- Editor play controls (doc/plans/editor.md): a play / pause toggle and a stop button
- Revisit later: save other entities from the hierarchy's right click menu (graphs only for now). The saver
  (nodes/fun/save.c) is generic but skips components with hooks (arrays), so a character or chunk comes back partial
- Editor docks: stacking several windows on one side (split it), then an editor option for what a drop on a
  taken side does: swap (the default now) or stack
- Hierarchy rows indented instead of prefixed with "-"
- Edit mode: no main menu, canvas lines showing the edges (blue)
- Much higher text contrast: black and white
- Click a TextureData label to open a texture window, MeshIndicies or MeshVertices to open a mesh window
- A smaller game viewport with the editor's buttons as docked icons round it, like gizmos
- A statistics overlay: counts of many things
- From the old editor notes:
	- a model inspector for blocks, characters and items; a resources viewer (io folders and their loaded files)
	- a node graph ui: nodes and connections; a function logging a blueprint's nodes
	- TextureData shown in the inspector's label; a component element for lists (MeshIndicies..) in a folded group
	- an editor style function: window colour, font sizes, element and header font colours and outlines
	- a tag filter dropdown on the hierarchy's header (Block, Item, Stat..)
	- a horizontal scrollbar
	- a test key for keyboard navigation mode
