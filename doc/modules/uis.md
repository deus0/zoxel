# UIs

- [3D UIs: layers and depth](#3d-uis-layers-and-depth): how 3D canvases draw against the world and each other
- [2D and 3D from the same code](#2d-and-3d-from-the-same-code): 3D windows, prefab twins, the deferred spawn gotcha
- [3D lists and scrolling](#3d-lists-and-scrolling), [toggle groups](#toggle-groups): a toggle's panel shown while on
- [The navigator](#the-navigator-lt-and-rt-through-the-taskbar): LT and RT through the taskbar, every navigator alike
- [Grids](#grids), [tooltips in 3D](#tooltips-in-3d), [render textures in 3D](#render-textures-in-3d)
- [Pixel edges and resizing](#pixel-edges-and-resizing): odd sizes, keeping an edge, a resize drawn the frame it happens
- [Texture masks](#texture-masks): frames drawn once, coloured as they're drawn
- [Glyph maps](#glyph-maps): a 3D text as one mesh, its letters from one texture (name labels, markers)
- [Gotchas](#gotchas) and [testing uis](#testing-uis)

# 3D UIs: Layers and Depth

How 3D UIs (a canvas in the world: npc labels, health bars, popups) draw against the world and each other.

Code: [src/ui/canvas3/sys/render.c](../../src/ui/canvas3/sys/render.c) (`canvas3_render_system`),
[src/rendering/rendering3/fun/element3.c](../../src/rendering/rendering3/fun/element3.c) (drawing one element, the passes),
[src/ui/canvas3](../../src/ui/canvas3) (canvases, elements, billboards), tests `ui3_occlusion` and `ui3_overlap`
([src/controllers/tst](../../src/controllers/tst)). The 2D canvas is [src/ui/canvas2](../../src/ui/canvas2), what sits on either
[src/ui/widgets](../../src/ui/widgets).

## How they draw

- A canvas (`Canvas3`; `ElementBillboard` ones turn to face the camera: `billboard_system`) is a transform in the
  world; its elements (`Element3`: frames, bars, glyphs) are textured quads laid out on it in pixels (`layout3`), the
  canvas `Scale1` metres high.
- Canvases may number 9000+, their elements under 100 each, so only elements are ordered, never all canvases:
  1. Each canvas gathers its elements (children, in tree order, at most 512) and insertion sorts them by layer
     (every frame for now; later: keep the order, rebuild it when its children or layers change).
  2. Its elements draw in that order: depth test on (the world, canvases already drawn), depth writes off, each
     layer painting over the one below. Any number of layers, no offsets.
  3. Then its depth is written (a depth only pass, colour off, `alpha_cutoff` 0.5), so canvases drawn after it hide
     behind it, whatever order the canvases draw in.
- The player's own canvases (3D huds: its menus, windows and their tooltips, the actionbar, loading; a canvas3 under
  its 2D canvas: `canvas3_over_world`) draw over the world: xr's eye render (`xr_eye_uis`) draws the world's canvases,
  then the eyes' lids over them, clears the depth, then the player's, so a wall nearer than a menu never hides it, and
  they still sort among themselves; a hand's ray on one is drawn again over them. Name labels, speech and popups stay
  depth tested, and under the lids (they clear the depth they cover: a label behind a wall showed on them) (tst
  `xr_ui_over`). Frame to frame, still, they draw the same elements and pixels (tst `xr_ui_steady`).
- A canvas with a `DistanceFade` (x, y metres) fades by its distance to the camera drawing it: whole within x, gone
  past y (not drawn), between them its `alpha` uniform (ui3D.frag) scales it, depth pass too; worked out each draw, so
  each eye and split screen camera sees its own. Name labels fade from 8 to 12 metres (tst `ui3_distance_fade`).
- A hidden element hides its subtree (`canvas3_gather` skips it): texts set their own `RenderDisabled` from their
  text (empty is hidden), so a hidden row's text came back when relabelled. It holds any
  number of elements (tst `ui3_many_elements`): every glyph is one.

## Learnings

- Depth offsets don't work for layers. Layers were offsets three times: in local z (`zox_depth_per_layer3`, then 0:
  layers fought), `glPolygonOffset(0, -5000 * layer)` (far labels and health bars showed through walls: depth units
  grow with distance), a world nudge a layer (`element3_layer_offset`, commit f96a61886: deep stacks stood out in
  front). Perspective depth packs its resolution near the camera, so any fixed offset is wrong somewhere; drawing in
  order (commit bda4636c5) is the same at every distance.
- Drawing state leaks between passes: set depth test, depth writes and blending where you draw (a layer once drew
  wholly over the one above it, all or nothing, flaky run to run).

## Translucency between canvases

Canvases aren't sorted, so a far canvas can draw after a near one. Where the near one is translucent (soft edges, a faded
panel), its depth write would clip the far one instead of it showing through.

- The depth pass discards pixels under half alpha, so only solid parts hide what's behind.
- Truly translucent panels are still slightly wrong where they overlap other canvases (rarely seen).
- Translucent world things (water, glass) drawn after UIs have the same problem.
- If it shows: sort the canvases back to front (cost: a sort of every canvas a frame), at least the translucent ones, or
  only those near each other on screen. Reassess sorting all UIs then.

# 2D and 3D from the same code

Games use both: 2D canvases (the screen) and 3D ones (labels over npcs, health bars, XR's menus). 3D uis are built by
the same spawn functions as 2D ones, so a window's code is written once (2026-11-18).

- `zox_huds3D` (src/ui/set/windows.c; on with XR) decides where menus and windows go: the 2D canvas, or a canvas3
  panel ahead of the player. It's the only global; everything else is per parent.
- `spawn_window` (windows/ins/window.c) on 3D huds builds a canvas3 root (placed by `ui_window3_pose`, set by huds:
  `huds3_pose`), a child of the player's 2D canvas, so taskbars, toggles, the navigator and closing find it as they
  find a 2D window. It gets `Window` and `PreInitialize` (window spawn systems run on `Initialize`: a map's, a
  taskbar's link). Its close button as a 2D one's (a twin): a gamepad's B clicks it (cancel_menu_system), no pop in (`LocalScale1` takes a root out of the 3D
  transform hierarchy).
- Prefab twins (src/ui/fun/prefab3.c, windows/pre/twins.c): a 2D prefab's `Prefab3` is its 3D twin, made by the 2D
  prefab's own function on a 3D base (`spawn_prefab_icon(world, element3)`, `spawn_prefab_grid(world, body3)`, ...).
  `spawn_ui`, `spawn_text`, `spawn_header` swap a prefab for its twin when the parent is 3D (`ui_prefab_for`), and
  put it a layer above its parent (`ui_layer3_set`). Twins are Elements too (selection, clicks, active states are
  every element's). Later modules add theirs on the exposed bases (`prefab_element3_twin`, `prefab_frame3_twin`):
  render textures, tooltips. Twinned: elements, frames, texts, labels (`prefab_label2t` too), icons, buttons,
  headers, bodies, grids, lists, scrollbars, handles, sliders, close buttons. `spawn_button` (toggles too) and
  `spawn_slider` swap too.
- huds' 3D roots: `huds3_spawn_root` (huds/fun/huds3.c), a canvas3 ahead of the head, the canvas's child; the start
  label and the load ui spawn into it with their 2D code (no 3D-only copies left in huds: the options window, the realm
  menus are 3D windows; the new realm menu's fields can't be typed in XR yet, Randomise works)
- Data systems don't care: grids lay out by `LayoutPosition` (layout3 reads it as layout2 does), icons get textures
  through `TextureData`, items, stats, quests, the map all fill their 3D twins unchanged.
- A 3D window keeps its spawn size (`window_fixed`, windows/sys/layout.c): the layout doesn't grow it to its rows, its
  grid or its header (2D floating windows still grow); a list row wider than it is cut to the room, and every row's
  text fits inside its own row, its glyphs a quarter of the row's height clear of each bevelled end, its padding
  counting (`list_rows_fit_width`, widgets/fun/list.c, with `TextFit`: a slider's text refits as its value changes). huds caps a menu's size in metres as it
  spawns (`huds3_window_pose`). Test: `window_rows_fit3`.
- Per parent, so a normal game's 2D windows stay 2D beside its 3D labels; a window spawned into a 3D parent without
  `zox_huds3D` isn't supported yet (it would need a 3D element root, not a canvas3).

## The deferred spawn gotcha

Spawned inside a system, a new entity's components aren't there yet (commands are deferred): `zox_has(window,
Canvas3)` was false on the window just spawned, so its children came out 2D. The 3D entities spawned this frame are
remembered (`ui3_spawned`, by `zox_current_time`) with their layers, so their children find them 3D; the search is
skipped when nothing 3D spawned this frame (2D's spawns pay nothing).

# 3D lists and scrolling

3D lists are 2D list windows (`spawn_window_list`) on 3D huds: spawn_list3 and its menus' branches are gone. What
follows (list3's own) is history, kept for its learnings: the list systems, scrolling and the stack are the same.

- `spawn_list3` (windows/ins/list3.c): a canvas3 window, a header, and its buttons in a list container laid out by the
  2D list systems (`list_system` places them by `ChildIndex` from `ListStart`, `list_render_dirty_system` shows
  `ListVisible` of them).
- Over `list3_rows_max` (8) rows it scrolls; navigating keeps the selection shown: `scroll_list_to_child`
  (widgets/fun/scroll.c), called by `element_navigation_system`, shared with 2D scrollviews (their handle moves too,
  through the list's `ScrollviewLink`).
- `set_list_start` splits from `set_scrollview_start`; a gotcha there: `ListStart` set in a system is deferred, read
  back it's the old value (the scrollbar handle stopped moving: tst scroll_wheel), so pass the clamped value on.
- A canvas3's height in metres is its `Scale1`; layout3 spans the canvas one high, so more rows means smaller rows
  unless the list caps its rows.
- 3D lists are `Window`s without `WindowLayer`: the 2D window stack (`canvas_stack_system`) skips them (it crashed
  reading one when a 2D window opened over a 3D list).

# Toggle groups

A toggle and the rows under it (its panel), shown while it's on (widgets/fun/toggle_group.c; the options menu's
Post Processing and its effects):
- the toggle is the group (`ToggleGroup`), its panel links (`ToggleGroupLinks`, any entities in its list: toggles,
  sliders, buttons), no array: `toggle_group_add(world, toggle, row)` links and indents a row (`ListIndent`)
- clicked (`ActiveStateDirty`), `toggle_group_event` shows or hides them (`toggle_group_show`): a hidden row is
  `ListHidden` and Invisible, its gap closed; a group in a group shows while both are on
- its list lays out again: a `ListFit` list fits the rows shown (`ListResizesParent`: its window shrinks or grows, as
  the stat bars'); a scrolling one (a window list, a tab) counts only shown rows in `ListStart`, `ListVisible`, its
  scrollbar and `scroll_list_to_child` (`get_list_shown_count`, `get_list_shown_index`, `list_rows_render`); the
  navigator passes hidden rows over
- tests: `toggle_group` (a fitting window: off its rows hide and it shrinks, on they're back), `options_tabs` (the
  Video tab's group clicked off and on, tst/options_video.bmp and options_video_off.bmp)

# The navigator: LT and RT through the taskbar

- huds/sys/navigator.c: paused, LT and RT step through the taskbar's uis one at a
  time, wrapping round: the one it's in closes, the next opens (through the taskbar's own toggle,
  `taskbar_frame_toggle`, so frames light as a click lights them), and the navigators' selections are cleared so
  `element_navigation_begin_system` selects in it.
- Every navigator alike: it reads LT and RT from all the player's devices; XR controllers are gamepad devices.
- The taskbar shows LT on the left and RT on the right in gamepad mode. Switching to mouse or touch hides both hints.
- "The one it's in": the one it last opened, else the selection's window, else the first open. A ui it moved into
  because it was already open (a hud: the action bar) stays open when it moves on (it closed the action bar).
- On 3D huds the taskbar is a 3D row above the menus (`spawn_taskbar`, raised `taskbar3_above`): the same frames (`taskbar_spawn_frames`),
  its panel the `WindowBody` so `link_window_to_taskbar` and `taskbar_begin_system` find frames the same way.
- `element_navigation_begin_system`: a gamepad with nothing selected starts in an open window with something to
  select (a `NavigationElement`), not one closing (`UIClosing`): any `Window`, no tag needed.
- Off while its player plays: `Navigator` is removed from its navigators (huds/eve/navigator.c, on the player state's
  `Dirty`), and every navigation system requires it, its selection cleared (in game the stick moved one round the action
  bar). The ui doesn't read the player state; its menus (paused), a dialogue and a bed (`zox_player_state_sleeping`,
  its "Wake") are other states, so their windows are navigated. See [inputs](inputs.md).

# Grids

- A datagrid's icons are `NavigationElement`s (datagrid.c, datagrid3.c): inventory, skills, stats, quests,
  crafting, gear.
- Tested by `navigator_grid`: a window of its own with a grid of frames (minimal: not the game's windows).
- `element_navigation_system`: in a grid (the selection's parent within 3 levels has `GridSize`) the stick's x steps
  one along and y steps a row (its columns); elsewhere x is the selection's own: a selected slider steps a twentieth
  (a byte one 1) a push, again every 0.25s held (`navigation_slider_system`, ui/navigation/sys/gamepad_ui.c).
- Tab windows: LB and RB show the tab before and after (`navigation_tabs_system`), the selection on its button; down
  from a tab is its list, up from the list's top its tab; a hidden tab's elements aren't stepped to, and `ChildIndex`
  neighbours are siblings only (tabs and lists share indexes). tst xr_options, options_tabs
- A stick's x is stored as SDL has it: right is -x (XR's controllers flip OpenXR's to match).
- Steps are by place in the window's NavigationElements; a grid's icons are spawned row by row, so one along is +1
  and a row is +columns.

# Tooltips while navigating (2D)

- A 2D tooltip follows the pointer. With gamepad, touch, or keyboard navigation, it sits beside the selected element.
- `tooltip_position_system` positions the tooltip before layout. It flips at the canvas edges and clamps the resulting
  position within that player's canvas, including in split screen.
- Tested in `tooltip_bounds` and `navigator_grid`.

# Touch item interaction

- Datagrid item icons have `HoldToClick`. A touch press starts `Holding` / `HoldTime`; after 0.45s the ordinary click
  event picks up or transfers the item. Releasing sooner only leaves it selected, so its tooltip shows without moving it.
- `ClickOnTap` opts an action icon into a click on a quick tap as well, preserving action selection. The actionbar slots
  carry it and the grid copies it to their icons. Mouse input keeps its existing click-on-press path.
- Moving the pointer off a held element cancels the hold. `hold_click` covers quick taps, completed holds, cancellation,
  action taps and mouse input through the ordinary click observers.
- Touch tooltips use the navigator's above/below-icon placement and remain after a quick tap. Holding emits solid 2D
  particles on the canvas, not inside the icon's clipped hierarchy. Their rim/orbit diameter grows from 6.7% to 25% of the
  viewport's shorter side; width is 0.6% with a four-UI-pixel minimum, and lifetime 0.45s. Quick taps are amber, a
  sustained hold turns existing and new particles cyan, and velocity combines orbiting with outward motion. Timed particles
  outlive their emitter briefly after release/pickup. Pointer and orbit pixels are converted to normalized canvas
  coordinates before emission. `touch_actions` saves tap, expanded-hold and held-item captures.
- Touch controls marked for actionbar avoidance move above the UI's `TouchAvoid` element when their bottom-anchored spawn
  bounds overlap it. The actionbar carries that tag, so buttons do not steal its taps.

# Quest log tabs

- The quest log has ToDo and Done grids on one window. ToDo excludes `QuestHandedin`; Done contains it. Handing in a quest
  with the log open marks the window `QuestsDirty` and rebuilds only the two grids in the spawn phase, retaining the active
  tab and window. `quest_log_tracked` also checks the tracked overlay, no-pickup icons, and Done/ToDo filtering.

# Tooltips in 3D

- A 2D canvas has one tooltip following the mouse; each 3D window gets its own (spawned by `spawn_window`, from
  `prefab_tooltip`'s 3D twin: a 3D text with a frame behind it). Uis link to the nearest `Canvas`'s tooltip as in 2D
  (a canvas3 is a Canvas).
- `tooltip3_follow_system` puts it beside its window, right of it at the height of the ui it shows (under the ui it
  covered the next one), a little nearer the eye, turned as its window is; metres a pixel are the window's
  `Scale1 / LayoutSize.y`. It has its own transform (`DisableParentTransform`).
- A 3D canvas without a tooltip isn't an error (the tooltip lookup logged for every icon).
- It's centred (`MeshAlignment`, `TextAlignment`): a 2D one's top right corner sits at the mouse.
- Its follow system is multithreaded, writing only its own transform: as a main thread system in `zoxp_update` it
  shifted the pipeline's sync points, and a race elsewhere lost the skeleton's `ActiveMesh` (the mirror found no mesh).
- Not right yet: it draws as a thin dark strip, no text visible (doc/todo/bugs.md).

# Render textures in 3D

- A render frame (the mirror, a mug shot) is a camera drawing into a texture shown on an element; in 3D its element is
  `prefab_render_texture`'s twin (the camera's texture on an element3).
- The camera and what it films are children of the frame, and in a 3D window that's inside the window's 3D transform
  hierarchy: any child with `Position3D` is placed at its parent plus its local position, so the camera moved onto the
  window (every 3D ui vanished from the eyes) and the filmed mesh away from its camera (blank). They get
  `DisableParentTransform`: kept in the tree (deleted with it) but placed by themselves.
- A ui over a character (its health bar, name label, marker: `canvas3_follow`) is its child, so it's deleted and hidden with
  it, with `DisableParentTransform`: it trails it, not turned or scaled with it. It gives its place
  in the pile over the head (`TrailStack`, `overhead_*`: a dialogue in 3D, the name, the health bar, a marker), not a height:
  `trail_system` puts each on those under it by their heights, easing as one comes, goes or resizes. It fades out as its owner dies
  (`on_ui_owner_died`), its body lies there after.
- Camera filtering (`CameraFilter`, `CameraRenderer`) wasn't the problem: 3D uis don't filter.

# Pixel edges and resizing

A 2D element's layout is its centre (`LayoutPosition`) and size (`LayoutSize`), whole pixels. Its edges are kept on
whole pixels too, so they never land half way across one and get rounded either way by the rasteriser:

- **An odd size is drawn half a pixel over**, its odd pixel on the side away from its `Anchor` (layout_system,
  `layout_pixel_offset` in src/transforms/layouts/fun/pixels.c). A child placed `size / 2` in from its parent's edge,
  the usual way, sits flush with that edge whichever edge it is. A mesh drawn from an edge or corner (`MeshAlignment`,
  now in layouts: texts, tooltips) is already on whole pixels and isn't moved.
- **An anchor point is a whole pixel** in from its parent's low edge (`floor(parent * anchor)`): a centred child of an
  odd parent sits half a pixel left and down, not across pixels.
- **Resizing keeps an edge on its pixel**: `layout_resized_centre(position, size, resized, sign, anchor)` is the new
  centre with the low (sign 1) or high (-1) edge where it was. A window's resize handles use it (widgets
  element_drag_system), and so does a window grown to fit its rows (windows `window_grown_keeps_side`).
- **A resize is drawn the frame it happens.** The mesh is rebuilt in `zoxp_locals` on `LayoutSizeDirty`
  (`layout_mesh_update_system`), the same frame its position is laid out, and rendering2 uploads 2D meshes in
  `zoxp_render` before the cameras draw, writing `MeshRenderCount` in place (a deferred set there landed after the
  draw: a new element showed a frame late). It used to be rebuilt on `LayoutSizeUpdate` the frame after and uploaded the
  one after that: a resized window was drawn with its new centre and a size two frames old, its kept edge off by half
  the change, and dragged by a mouse it wobbled.
- `LayoutSizeDirty` must be added by `zoxp_update` (all its producers are): one added after `zoxp_locals` becomes
  `LayoutSizeUpdate` at `zoxp_remove` and its mesh isn't rebuilt.
- tst `window_resize_frames` reads back every frame while each side is dragged a pixel a frame, and finds the edges in
  the pixels: the kept edge never moves, the dragged one moves a pixel a frame (`zox_tst_save_frames=1` saves them).

# Gotchas

- `zox_instance(prefab)` declares its own `entity e`: inside a branch it shadows an outer `e` (every 2D window crashed
  when the 3D branch was added); use `zox_ins(world, prefab)` to assign.
- Child order: a fragmenting `ChildOf` reorders children when one changes table (a row gets a `SettingLink`); lists
  order by `ChildIndex` (`get_list_children_ordered`); `spawn_ui` parents non fragmenting.
- `prefab_gamepad` carries SDL's controller: an instance with no SDL controller behind it is closed and deleted.
- A gamepad's first input switches the player's device mode (that press is spent on it), until then it's `Disabled`.

# Testing uis

- `zox_log` goes to the test's log (tst/<folder>/<name>/<name>.log), not the console: grep the log for debug lines.
- `zox_tst_set_setup(name, setup, menus)`: menus 1 stays in the menus (the test drives them), 0 autostarts a game.
- Script a gamepad (huds/tst/navigator.c): a plain device (`prefab_device`, `Gamepad`, a navigator, its buttons and
  stick), its buttons written in the inputs phase (`zoxp_inputs_extract`) as pressed or released this frame, the way
  the XR simulator scripts its controllers (`xr_sim_script_*`). Wake it with a first press before the real one.
- Screenshots per step (`zox_screenshot_request`), then look at them: `montage` a set into one image. Request a
  screenshot on a frame you know the state's right, not on a fixed frame of a cycle (it missed the window).
- tsts: `navigator` (a gamepad, 2D: pause, LB and RB, every ui, a grid), `xr_navigator` (3D: every ui 3D, a tooltip),
  `xr_options` (a 3D list scrolling), `scroll_wheel`, `list_order`, `ui3_occlusion`, `ui3_overlap`
- 3D uis against the world (`ui3_occlusion`, `ui3_overlap`):
  - Turn fog off: 3D UIs are fogged like the world, far off pure red isn't red any more and a test sees nothing.
  - Flat bare land (`zox_flatlands`, `zox_disable_towns`, `zox_disable_vegetation` in the test's setup): random hills,
    homes and trees stood in front of the far UI, run to run.
  - Place things along the camera's real view (its `Rotation3D`), and keep the head camera's 180° turn
    (`is_camera_positive_z`) when overriding its rotation, else it looks back through the player's own head.
  - Count pixels of a pure colour over the whole screenshot, not one pixel at the middle.
  - Check the bug back: the test failed on the old offset (125+ red pixels through the ground 50 blocks off), and an
    earlier version passed on both (too near, the old offset held up there).

## Styles

The ui style (`ui_style`, src/ui/fun/style.c) groups the ui's colours, decoupled from the code that spawns it:
- Its children are element styles, each tagged as the element it styles (`Element`, `Button`, `ButtonDisabled`,
  `Header`, `Window`, `WindowFooter`, `CloseButton`, `Frame`, `ElementHandle`, `Tooltip`, `IconOverlay`), holding
  that element's colours: `FillColor`, `OutlineColor`, `FontFillColor`, `FontOutlineColor`, `SelectedFillColor`,
  `SelectedOutlineColor`, `ActiveColor`. Each ui module spawns its own at its import (`zox_styles_widgets`..), the
  engine's defaults; they're disabled, so no element system matches them.
- Spawns read them, `style_fill(world, zox_id(Button))`, `style_font(..)`, and link the element to its style
  (`link_element_style`, `ElementStyleLink`).
- A slot's frame takes the style of what's in it, so an item, a skill, a pal, a stat and a quest are told apart
  (`ItemFrame`, `SkillFrame`..: `spawn_data_frame_style`, containers/sys/frame.c); empty, the plain `Frame`'s. The picked
  action's grows and takes its colour whole (widgets/sys/lit.c); one that's on has blocks marching round it (`IconOn`).
- A window in a style of its own: `spawn_window_styled`.
- The ui style links its canvases (`UiStyleLinks`, spawn_canvas). `Dirty` on it restyles them: every linked element
  takes its style's colours and its texts its fonts (eve/style.c, tst `window_restyle`).
- A game sets them: zoxel picks each from its theme (gam/zoxel/colors/sys/colors.c), its own at boot, its realm's as it's
  made, the open menus restyled. The editor's windows keep the editor's colours (the editor theme unlinks them).

## Masks

Add `Mask` to any 2D UI element to clip its descendants to its rectangle.
The masks module observes `Dirty` after layout and transform changes and stores
the intersection of all ancestor masks in `LayoutClip`, in canvas pixels from
the bottom left. OpenGL and Vulkan use it as a scissor rectangle. UI raycasts
intersect pointer bounds with the same rectangle.
3D windows (a canvas3 each) use the same masks: a scissor can't cut a panel in the world, so `element3_clip` turns
the clip into a rectangle in the element's own mesh plane and `ui3D.frag` discards the pixels outside it (tst
window_list_clip3). A 3D element's `Position2` is a share of its canvas's width and height (layout3), a 2D one's in
canvas heights: `mask_rectangle` reads each its way.

## Scroll areas
The list is the scroll view's viewport (like Unity's): it has the `Mask`, sized to the area between the scroll
bars that show (`scrollview_fit_list`, `src/ui/widgets/fun/scroll.c`), so rows never draw or take the pointer under
a scrollbar. Spawns pass their sizes (`scrollview_fit_list_size`, a deferred spawn can't read them yet). Window resizing and the
horizontal bar showing or hiding refit it.
A grid's scroll view has no horizontal bar (`spawn_scrollview`'s `horizontal_bar`): its columns fit its width
(`window_grid_fit`), only its rows scroll. A list's has one, for rows wider than it.


Scrollviews add `Mask`. Lists still disable rows outside their visible index
range. When rows extend past the viewport width, the bottom scrollbar sizes
its handle to the visible fraction of the content. Dragging the handle changes
`ListScrollX`, which offsets the rows during layout.

## Pan views
A freeform list (`ListFreeform`) made pannable (`make_list_pannable`, `src/ui/widgets/fun/pan.c`): right drag pans
it, the wheel zooms about the pointer in steps (`pan_zooms`), `pan_view_set_zoom` zooms to fit. Its children are
placed by hand at zoom 1; zooming scales their positions, sizes, lines (`LayoutLinePoints`) and fitted texts
(`TextFit`), from the zoom 1 places each keeps the first time it's placed (`PanBase`, `PanFontSize`): spawn at zoom 1,
then `pan_view_apply`. In a scrollview it has no scrollbars and shows all its children, its `Mask` clips them.
In a system the zoom is set deferred: `pan_view_zoom` places with the new zoom, not by reading `ListZoom` back.
A gamepad pans the one its navigator's selection is in: the right stick, LT and RT zoom (`pan_view_stick`).
A right click released without dragging adds its `RightClick` (`Clicker` the player, `PanMenuPoint` where, at zoom 1): its owner observes it (the nodegraph window's create menu, editor `NodegraphView`).
The editor's nodegraph window is one (tst `pan_view`, `pan_view_stick`, `nodegraph_view`). The big map's view is one
with no children: one texture, it reads its scroll and zoom itself (`map_view_look`, src/maps/sys/view.c, tst map_pan).

## Virtual lists

The editor hierarchy uses a `VirtualList` viewport with `ListVisible + 1`
ordered slots. The slots are reused until the viewport's visible row count
changes. `ListStartLink` anchors the viewport to a scene entity and each
`RowTargetLink` identifies the entity shown by a slot. Unlinked slots are hidden.

The hierarchy walks the scene depth first to count rows and bind the visible
page. Wheel scrolling moves relative to the anchor, and the scrollbar uses the
count from the walk to size its handle and resolve a drag. The hierarchy fills
each slot's label and fold arrow on `Dirty`. Search walks through folds and
shows matching rows at depth zero. Tests cover 5,000 entities in `virtual_list`
and 3,001 rows in `hierarchy_big`.

## Item lists, dropdowns and menus

An item list owns a popup below its button. The popup owns its item buttons in `ChildIndex` order. Opening and
closing the list changes `RenderDisabled` on the popup and its descendants. A pointer click outside closes the
open list.

`spawn_dropdown` creates the options as item entities. Picking one sets `DropdownSelectedLink`, closes the popup,
and marks the dropdown `Dirty` so its button shows the selected item's label and observers can react.

`spawn_menu` creates a standalone menu. `spawn_menu_item` adds an item with a `ClickEvent` that runs when the item
is clicked. The menu closes on that click. Use `item_list_set_disabled` to grey out an item and disable its click.
Use `item_list_set_checked` to make a menu item a toggle and set its initial state. Clicking flips the state, and a
checked item shows a tick.

## Menubar

`spawn_menubar(world, canvas, parent, size, position, anchor)` creates a frame with the supplied width.
`spawn_menubar_menu(world, menubar, "File")` adds a named menu button to the strip.
`spawn_menu_item(world, menu, "Open", click)` returns the new item. One menu opens at a time. With a menu open,
hovering another button on the same bar switches to its menu. The bar and its menus sit at `menubar_layer` (224): over
the canvas's windows (a game's hud under the editor's bar), under the popups (240). Tests cover `dropdown`, `menu`,
and `menubar`.

A right click's menu: `spawn_context_menu(world, canvas, player, title, target, items)` puts a menu titled `title` at
the mouse (moved to fit its `items` in the canvas), opens it, and deletes it once it closes; its items are
`spawn_menu_item`s, their clicks read `context_menu_target(world, event.clicked)`. Test: `context_menu`.

## Window search

Any window can have a search: `spawn_window_search_button` (`src/ui/windows/ins/search.c`) puts a button in its
header that shows a bar under it (`WindowSearchBar`): an input field and a name / tag dropdown. The body shrinks to
fit (the window's `Dirty` observer). Closing hides the bar, clears the text and selects the first item.
`window_search_get` reads the lower-case text and the selected item's `ChildIndex` while the bar is open.
`window_search_match` compares ignoring case. Typing or changing the type adds the core `Dirty` to the
window's list so its rows update. The editor's hierarchy (flat
matches, by label or an id's name), files (by name or extension) and inspector (by row text or component name) use
it. Tests: `window_search`, `hierarchy_search`, `files_search`, `inspector_search`.

## Docks

`src/ui/docks` arranges canvas children with `Docked` and `LayoutSize`. The top anchor
`{0.5, 1}` makes a full-width strip with the element's height and no resize handle.
The left and right docks run below the strip, with the bottom dock between them.
The game view fills the remaining rectangle in single-player. Windows fit their own
contents on `Dirty` after their dock size changes. Test: `window_docks`.

Tabs (`docks/fun/tabs.c`) sit over that rectangle: a strip along its top, the scene's tab first, then one for each open
content. A content is any canvas child: `dock_tab_open(world, canvas, content, title)` places it, sizes it and picks its
tab. Only the picked one shows, the scene's tab hides them all.

- Its `Target` is what it edits: `dock_tab_find` it before opening another and `dock_tab_select` the one there.
- Deleting it closes its tab, the x does just that. The last one open is picked next, with none left the strip goes.
- It gets the core `Dirty` when it's resized or shown again: fit its insides and hide what it keeps hidden then.
- It is above a game's hud and floating windows, under the menubar. Its children set their `Layer` over its own.

Test: `window_tabs`.

# Texture masks

Frames (`TextureMask`: buttons, windows' headers and bodies, 3D frames) are drawn once by the frame graph as a mask:
its fill red, its outline green, each 180 (`texture_mask_base`) shaded by the graph's gradient and bevel. The ui
shaders (`ui.frag`, `ui3D.frag`, `zox_ui_mask` in view.glsl) colour it by the element's `FillColor` and `OutlineColor`
as it's drawn, premultiplied (blended one, one minus its alpha). A select, an active outline or a theme change sets
the colours and draws nothing (`texture_recolor`); a resize still draws it again. An element with its own pixels
leaves the tag off. Tests: `texture_mask` (a mask coloured equals the frame drawn in its colours), `mask_select`.

# Glyph maps

Glyphs always draw on a transparent background: a letter is its fill and outline only, never a box behind it (the
VR glass look's backdrop under 3D text made name labels solid white boxes, their white outline at half alpha), in 2D,
3D, by glyph or by glyph map (tst `ui3_glyph_map_pixels` counts backdrop pixels: none).

A text's letters are glyph entities by default: an element each, its own texture drawn by the glyph graph, its own
draw calls (menus, windows, everything else). A 3D text can opt in to a glyph map instead (`TextGlyphMap`, the
`prefab_text3_mapped` prefab): name labels (src/stats/sys/world_labels.c) and markers (src/markers/ins/marker.c) do,
through `spawn_label3`'s text prefab. A name label went from 17 entities and 15 elements drawn (its canvas, frame,
text and 14 glyphs) to 3 entities and 2 elements.

- The map (glyphs' `GlyphMap`, src/ui/glyphs/pre/glyph_map.c): one texture, a cell a glyph, 16 a row, each cell drawn
  by `glyph_draw` as a glyph's own texture is (the same pixels, a mask: fill red, outline green). One a look, its
  key its cell size (the text's `TextResolution`, at least `font_texture_min_size`), `FontThickness`,
  `OutlineThickness` and `CentredGlyph`; found by `glyph_map_find`, spawned the first time, kept. Drawn by
  `glyph_map_draw_system` (`GenerateGlyphMap`), again when the font file loads.
- The text (src/ui/texts/sys/glyph_map.c, `text_glyph_map_system`, when its text changes: `Update`): one element3,
  its mesh a quad a shown letter, placed and sized as its glyphs would be (`calculate_position`: alignment, padding,
  font size), its uvs its letter's cell. It links its map as its texture (`MeshTextureLink`, `element3_draw` binds
  that when it has no texture of its own), and is coloured as a 3D glyph is: a mask (no backdrop), its `FillColor` and
  `OutlineColor` its font's (`set_entity_text_fill` sets both).
- It draws as any element3 does: a canvas's layers, `DistanceFade`, the per eye culling, opengl and vulkan.
- A look is fixed once it has its map: a text whose thickness changes later keeps its first map.
- Tests: `ui3_glyph_map` (a quad a letter, uvs in their cells, the cells equal the glyphs' textures, a plain text
  still spawns glyphs), `ui3_glyph_map_pixels` (a plain and a mapped label drawn at one place: the same pixels),
  `name_labels` (a name label is three entities).
