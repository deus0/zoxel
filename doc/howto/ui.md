# UI: sizing windows and lists

How a window and its list get their size, in 2D and in 3D, and what to do when a row doesn't fit. The module's
details are in [modules/uis.md](../modules/uis.md), the feature in [design/ui.md](../design/ui.md).

## One spawn, 2D or 3D

Spawn a window with `spawn_window_list_on` (a menu of rows) or `spawn_window` (your own body). The same code makes a 2D
window on the screen, or a 3D one ahead of the player when `zox_huds3D` is on (XR). Don't write a 3D copy.

## How a window gets its size

- At spawn: wide enough for its title and its widest row, no wider than its canvas (its fonts shrink if it would be).
- 2D, floating: the layout (`window_layout`, src/ui/windows/sys/layout.c) grows it to fit its widest row, its grid's
  first cell and its header's buttons. A resize can't make it narrower than them.
- 2D, docked: its width is its dock's. Rows wider than it are cut by its mask and scroll sideways.
- 3D: it keeps its spawn size. Its height in metres is set once (huds caps a menu's height and width so it fits the
  view), and the layout never grows it, as a bigger window filled a headset's view.

## What's in a window as it's resized

A resized window's body gets its new `LayoutSize` and `LayoutSizeDirty` (`window_layout`); what's in it follows by one
of two rules, so a new window's contents pick one instead of code of their own:

- **Fill**: a child sized from its parent, `AnchorSize` (a fraction of its parent's size), follows every resize of
  it (`anchor_size_children_system`, layouts). The map's view is one: its texels keep their pixels, so a bigger map
  shows more land (`MapTexelPixels`).
- **Scale to fit**: `scale_to_fit_add(world, body, size)` scales the body's contents by the least of its width and
  height over the size they were made for, as a pan view's zoom does (positions, sizes, lines, `TextFit` fonts:
  elements2 fun/pan.c). The id card and the mirror are.

A render frame (a mirror, a mug shot) is its size: its texture and camera follow its `LayoutSize` (`FixToLayout`).
`window_contents_resize` checks both rules on a fixture and saves a picture before and after.

## When a row doesn't fit

- In a 3D window, nothing to do: a row wider than the window is cut to it, and every row's text (a button's label, a
  slider's name and value) shrinks its font until the whole label fits inside its own row, clear of its bevelled ends
  (`list_rows_fit_width`). A row keeps its height; a slider's text refits as its value changes.
- Keep labels short anyway: a shrunk label is harder to read in a headset.
- For your own text in a fixed width (a title, a field), add `TextFit` with `TextFitFontSize` (its full size) and
  `TextFitWidth` (the room): `text_fit_system` shrinks it.

## Testing

`window_rows_fit3` spawns a 3D and a 2D window list, narrows both and checks the 3D one kept its size with its wide row
shrunk, while the 2D one grew back. Copy it for a new window kind: `bash bsh/tst.sh window_rows_fit3`.
