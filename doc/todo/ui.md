# UI
UI, map, inputs, editor: features to do, by module. The near queue is in [next.md](next.md).

## UI and Huds
- xr: the options window is too big in view, its close button hard to reach; sized to the view (2026-12-16)
- Sliders and scrollbars: click the track to jump there; sliders on integers snap to them on release, and show
  their points with little arrows
- The ui scale setting applies as you drag it. Needs a design call first: a live resize ends the slider drag;
  ui_settings_on_dirty sets ui_scale, read only by uis spawned after. Then respawn or re-layout the scale
  dependent uis, from src/ui/sys/settings.c
- More options in the pause menu (return, exit game), with tests: they regress, test them in game too
- Textures from blueprints, as models are: frames, icons and others as nodes, for reuse
- A slider's text at depth 5 while sliding
- A float Size2 on ui elements, for mesh resizing
- A stats panel on the taskbar, with its header and window
- Pause: a blacked out screen that blocks clicks on other uis and closes the game uis; game uis behind a blur
- Game uis in the realm's colours, so play feels apart from the main menu
- Button highlights: their own HighlightColor and outline colour, lerped to, not just brightness
- A smaller close button: a square with a circle pattern, an icon instead of the X
- Glyphs for keys and buttons
- Loading screen: a cancel button, the count of chunks loaded
- A confirm screen before deleting a realm (huds/eve/realm_load.c has a TODO for it)
- A log at the bottom left: new lines fade out, a line on level up; a log window in the game menu with older lines
  (game_log keeps none yet)
- An item's quantity label as the icon's child, held by the mouse too
- Tooltips on empty part slot frames
- A selected icon's frame outline updated; a selected text option's glyph colours
- The build's version and date at the main menu's bottom right
- A label top left over the stats: the selected block or npc
- A generated mouse cursor texture (an arrow)
- Windows: a maximize button on the map's header, a resize grabber at the corner

## Map
- Markers on the map and minimap (player markers are in, maps/sys/marker.c):
	- npcs: peaceful, hostile, quest givers
	- quest states: ! a new quest, ? hand in
	- a town at the minimap's edge with a town icon, hinting where to go (edge markers for important things)
- A mask round the map
- Only changed pieces update, not the whole map; the map texture apart (spawned with the map, a tunk's child,
  disabled while its ui is closed, updated as its chunks change)
- Zoom: + and - buttons on the header, and the scroll wheel (MapZoom exists)
- Fog of war: chunks the player explored; a region's explored share, and its name
- Opening the map fades it in from the player, a piece at a time
- Town names over towns
- Heights blended into the voxel colours, for a mappier look
- A compass showing north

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
