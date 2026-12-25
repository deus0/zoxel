# current.md items: reports before their fixes

Why: doc/todo/current.md items that need a look before a plan. Each goal a report: file:line references, the cause or
the place to change, the smallest fix, under 40 lines. No code, no commit.

## Goal 1: clothes' skin holes check only on unripped garments
current.md 3, item 1: clothes_res6's skin holes check fails by seed; ripped clothes have holes by design. Read the
clothes test (gam/zoxel/characters/tst/parts/clothes.c) and how a garment is ripped (gam/zoxel/characters/sys/equipment.c,
spawn_realm_shirt_rips). How can the check tell ripped from unripped (an existing component or tag first; a new tag
only if nothing fits)? Which garments does the test check now?

## Goal 2: the xr start label: the left controller's start button
current.md 0.5, item 2: a label beside the taskbar's game menu button naming the left controller's button that is
start (the menu button), the way a gamepad's start shows. Find: where the xr taskbar is made (grep taskbar in
src/xr and src/huds), how the left controller's buttons are read (src/xr fun/controller.c, the runtime's button
callback) and whether that button already maps to the game's start action (grep the start action in src/inputs or
src/actions), and how input labels or glyphs are shown elsewhere (a gamepad's button hints). The smallest change for
the label and, if missing, the mapping, with the files.

## Goal 3: placed terrain blocks fading in
current.md 0.5, item 4: vox blocks fade in when placed (tst furniture_place), terrain blocks don't (doc/design/blocks.md).
How vox blocks fade (grep fade in src/items, src/vodes, mesh_fade_of), how a placed terrain block reaches its chunk's
mesh, and how it could show first as a cube fading in, then join the mesh. The files to change.

## Goal 4: the options window's width on the Quest
current.md 4, item 6: about 90% of an eye's width on the Quest (62% in the simulator; capped at 35-40% in 886c69641).
How its size is worked out (grep the cap from 886c69641 in src/xr and src/ui), and why a headset's eye could make it
differ from the simulator's (fov, eye resolution, ui scale). Name the values to log on the headset to tell.
