# Portals

Two places joined: what goes in one comes out of the other. `src/portals`; it knows nothing of what opens them.

## Who owns what

- `src/portals`: portals, pairs, their views, going through, the ground past them. It asks others for what they have:
  holes in the ground ([colliders](colliders.md)), a camera drawn into a texture ([cameras](cameras.md)), a mesh drawn
  twice (rendering3), land round a point (streaming)
- `src/skills/portals`: the skill that shoots them, whose they are, their colours ([skills](skills.md))
- `src/towns`: the portals between towns, below
- `src/maths/bounds/quad3.c`: the maths of the way through
- a portal is its terrain's child, or its caster's (the skill's), a view its camera's and its portal's: each goes with
  what it's on

## Using them

- open a pair: `spawn_portal` twice, `portals_link(world, a, b)`. Shut it: `portals_unlink`, or either gone: `portal_close` shrinks it
  away, a delete is at once
- on the ground, checked first: `portal_surface_fit`, then `portal_place`; add `PortalAttached` for it to go with its wall
- something of its own that goes through: `portal_crossing`, then `quad3_carry` and `quad3_turn` of the pair it gives
- know a body went through: an observer of `PortalTraversed` on it
- played: `/give skill me portal`, then the skill's slot and the use button. The first ball opens the blue one, the
  second the red, the next moves the blue again

## A portal

- A flat rectangle on a surface, `Size2` wide and high (metres), coloured by its `Color`
- Its `Rotation3D`: +z out of the surface, +y up it. `quaternion_from_normal_up(normal, up)` makes one for any surface:
  give it the world's up on a wall, the way its maker faces on a floor or a ceiling
- `spawn_portal(world, prefab_portal, terrain, point, rotation, size, color, lifetime)`: `portal_surface_offset` off
  the surface, and over it wherever they are and from any distance: depth comes from w ([maths](maths.md#depth-from-w)), a few steps
  nearer (`zox_gpu_layered_begin`, rendering3). It goes with its terrain; `lifetime` in seconds, 0 for permanent

## Pairs

- `PortalLink`, a link each way. `portals_link(world, a, b)` opens a pair and shuts whichever they led to before,
  `portals_unlink` shuts one, and a destroyed portal shuts its other
- A portal without a link is shut
- Nothing else is stored about the pair: the way through is worked out from where both are now, so either can move

## Its size, opening and closing

- `Size2` is its opener's to give: a doorway's `portal_door_size` (1 by 2 metres, two blocks by four) unless it says. The
  skill's are its caster's size
- `portal_open_in(world, e)`: a new one grows to its size in `portal_open_time`. It can be gone through at once: only its
  picture grows (`PortalOpened`), never past its size, it'd cut into the blocks by it
- `portal_close(world, e)`: it's no portal at once, its other shut, and what's left shrinks away in `portal_close_time`.
  Both spawn a tween, so from the main thread
- Replacing one: link its other to the new one, then `portal_shrink` the old, not `portal_close`: a link taken off in the
  frame it's set wins
- A narrow one's hole is as wide as the body in front of it, so walked at a little off its middle nobody catches on its
  sides, and they come out as far across as they went in

## Saved

- A portal under a saved entity is saved with it ([saves](saves.md#gameplay-trees)): its place, `Size2`, `Color` and
  `PortalLink`, by their ids. The skill's are their caster's children, so they're in a player's journal
- Not in it: its views, cameras, textures and buffers, made again when it's seen, and its land
- Back, it's on no terrain until its caster is (`portal_land_system`), so nothing goes in it, and its wall isn't looked
  at until its blocks are loaded. A wall gone since closes it
- One spawned on a terrain (`spawn_portal` with one) isn't saved: its maker makes it again
- A respawn starts a new character: its portals go with the old one

## On a surface

- `portal_surface_fit(world, terrain, &quad, step, except)` finds a portal room before it's opened: solid blocks behind all of
  it, nothing in front, over no other portal. Where it's asked for, else the nearest place along the surface, `step` metres
  at a time, up to half its size away or a block; 0 without one. `except` is the portal it replaces
- `portal_place` moves a portal there: its pair, its colour and its view stay
- `PortalAttached`, for one that goes with its surface: `portal_surface_system` looks behind it every
  `portal_surface_rate` seconds, and it's gone once a block there is. Chunks not loaded, or coarser far away, say nothing

## Between towns

A city or a town has a portal to another far off, in a building of its own (2026-12-25).

- which leads where: `town_portals_pair` (`src/towns/fun/portal_pairs.c`), from the seed and the regions' places alone, so
  both ends say the same before either's made. The world's in squares of 8 x 8 regions, in groups of 4 x 4. A group's
  squares are paired, land with land first, and the towns of the two are, cities first. Those over are paired with each
  other nearby, an odd one out has none
- a region with no dry room for its city or town gives the portal to its first village
- the house (`fun/portal_house.c`): one room, its front open, the portal a doorway's size on its back wall. It's placed after
  the homes, so those are where they were without it. A `PortalHouse`, no `Home`: nobody's given it to live in
- its portal's shut until someone's within `town_portals_reach` (96 metres). Then the region it leads to is loaded by a
  streamer of its own (`PortalScout`), no land, and the two are linked (`sys/portals.c`). Nearer still the portal has the
  land there loaded, as any does
- its wall dug away it closes, and is shut each time after. So is one whose region over there had no room for any
- on the map a doorway marks each house, while it's on it (`map_portal_marker_system`): past the edge only its town's square shows
- seen as a map: `bash bsh/tool.sh portals` ([tools](../engine/tools.md#portals-which-towns-lead-where))

## The way through

- `quad3` (`src/maths/bounds/quad3.c`) is the maths: `quad3_turn` the turn from one to the other (rotations,
  velocities), `quad3_carry` a point, `quad3_crossing` whether a move went in at the front

## Going through

`portal_traverse_system`, after the terrain's collisions, for any body with a `Bounds3D` and a `Velocity3D`: players, npcs,
thrown things. Not one with `NoClip`. A portal is only for the bodies of its own terrain (`TerrainLink`).

1. **A way in.** By an open portal a body gets a `ColliderHole` ([colliders](colliders.md)): the blocks behind the portal,
   as wide as it is, aren't there for that body. Everything else still collides, and so does the wall for everyone else.
   No hole, so the wall stays shut, when the way out has a block in it or its chunk isn't loaded
2. **Through.** One point of the body crossing the portal is it gone through: its eye in first person, so the view never
   jumps, else its middle. The point is followed from the frame before (`PortalPoint`), so a fast body can't step over
3. **Out.** Its place, rotation and velocity are carried by the pair. It's kept inside the edges of the portal, and
   against its gravity (out of a floor) it leaves fast enough to clear it. One that stands (`Balanced`) is stood up again
   and keeps the way it looks: the turn goes to its heading and its view's pitch, a roll is dropped
4. **Clear.** `PortalExit` is the portal it's still coming out of, its hole until all of it is out. Going back needs
   more than going in did (`portal_lead`), so a body standing in a portal doesn't flicker between the two.
   A head swaying or turning round just out of one doesn't take its body back: it's moved out by as much (`portal_back_speed`)

Its light ([day and night](../features/day_night.md)) is the one it had while its head is in the wall, dark in there.

What has no `Bounds3D` goes through on its own: `portal_crossing` is the first open portal in a move's way, a projectile
asks it (`projectile_portal`, src/skills/fun).

A player's aim (its raycaster's `RaycastVoxelData`) carries on out of the other side (`portal_raycast_system`): it hits, digs and places
at what it sees there. Not an XR hand's yet.

`PortalTraversed` is an event on the body, for whoever cares it went through.

## The ground past it

`portal_stream_system`: a camera that loads its terrain (`Streamer`), `portal_stream_distance` (32m) from a portal, makes
the other of the pair a streamer too, so its chunks are there before anyone goes through. It stops at 40m. Until they're
there the way in stays shut (Going through, 1).

- `portal_stream_far` (6) chunks round it (`StreamerFar`), not a player's `terrain_lod_far` (16): 169 columns, not 1089.
  The rest comes once someone's there
- not when the camera's own ground, whole, is there already: a pair in one room loads nothing more
- the land of a pair that's gone goes the next time a player moves a chunk

## Seeing through

`portal_views_system` gives a camera a view of its own past each portal it looks at (`PortalView`, `PortalViewer`): a
camera at the same place to the way out as the first is to the way in, with its lens. It draws first (`CameraEarly`,
[cameras](cameras.md)) into a texture, and the portal shows each pixel the point of that picture behind it, so it lines up
from anywhere.

- It's clipped at the way out (`CameraClip`): the wall it's on, and what's behind, isn't in the way
- Its outlines are the portal's to draw, from the view's depth and mask, as its picture has none ([outlines](../features/outlines.md))
- Only for open portals in view, seen from the front, nearer than `portal_view_distance` (48m), a camera's nearest
  `portal_views_most` (4). Else a portal is its colour, turning slowly
- A portal seen through a portal: a view has views of its own (its viewer the view, not the camera), `portal_view_depth`
  (3) deep, the last portal its colour. Only of the portals seen in the way out it looks through (`quad3_window_planes`)
- The deepest is drawn first (`CameraEarlyOrder`), so no texture is drawn while it's read
- `portal_views_most` is for all of a camera's, those in each other too: the ones it sees itself first, then the ones in
  the nearest of those. However many portals there are, or facing each other, it's never more
- **See Through Portals**, a toggle on the options' Video tab, on by default (`/set see-through-portals 0`): off, every
  portal is its colour, no view is drawn and their textures go after `portal_view_keep`. You still go through. In XR too
- `portal_view_scale` its resolution to the screen's, `portal_view_rate` frames to a picture (it stays lined up between,
  a picture keeps the matrix it was drawn with). Each is a launch argument, the depth and how far it streams too ([commands](../engine/commands.md))
- `portal_views_spawn_system` makes views on the main thread, `portal_views_system` moves them on the workers
- A view not wanted stops drawing at once, and goes with its texture after 5 seconds, or with its portal or its camera

## In a headset

Each eye sees through a portal from where that eye is (2026-12-25), so the other side has depth as the room does.

- **One view, two pictures.** A portal in view has one view camera for the headset, not one an eye: a pair, its limits and its
  depth count the same as on a desktop. Its texture holds the left eye's picture and the right's side by side, a gap between
  (`camera_eye_viewport`, cameras)
- **Its eyes.** The view has the turn and move through the pair (`CameraCarry`). At the draw each eye's own pose, the
  latest the headset gave, is carried by it, with that eye's lens (`xr_early_draw`, src/xr/fun/eye_early.c), deepest first,
  before the eyes. `PortalPicture` keeps a matrix an eye, and the portal shows an eye its own
- **Culled once for both**: a view's frustum is the head's, widened by `portal_eyes_reach` (10cm), more than an eye is
  off it
- **Multiview** (both eyes in one pass): on Vulkan the views are drawn an eye at a time and the portal picks its picture by the
  view's index. OpenGL's multiview programs can't draw one eye alone, so there portals are their colour
- Its outlines follow the headset's: none while Post Processing is off, as in the eyes
- **Going through**: the eyes are what goes through, by the stick or by leaning in. They come out where they went in, turned with
  the pair, at the same speed (`xr_body_traversed_event`, src/xr/fun/body.c). The head's never pushed, so leaning back past
  twice `portal_lead` goes back through
- A portal that tips you over (a floor's to a wall's) stands you upright, clear of it. The view doesn't ride the body's
  speed ([vr](../features/vr.md)), so you aren't flung as on a desktop

What was planned, and why not: a view camera an eye would have made twice the cameras, culling and textures, and cut the four views
a camera may have to two portals. One picture for both eyes looks flat, like a poster on the wall.

## Bodies half through

A body in a portal shows on both sides. While it has a way in (its `ColliderHole`), it and each mesh under it, what it
holds too, have a `MeshSplit` (rendering3, `mesh_split_set`): the matrix that carries it to the other side, and a plane on
each. Its meshes draw twice, where they are and carried, each cut at its own portal's plane in the shader (`split_plane`),
so the two halves make one body. Whole meshes draw as before, their plane zero. Chunk culling doesn't hide a split mesh:
its other half may be in view.

## What it costs

`perf_portals` (2026-12-25, with the outlines in their pictures, which cost nothing it can tell; release, an AMD Radeon desktop, no vsync): milliseconds a frame over the same room with no
portals, measured before and after each. In brackets the portals' own systems, the rest is drawing their views.

| In view | Views | OpenGL, a 19ms frame | Vulkan, a 6ms frame | Vulkan, the gpu's |
|---|---:|---:|---:|---:|
| a pair shut | 0 | 0.0 (0.03) | 0.0 (0.03) | 0.0 |
| a pair | 2 | 3.5 (0.06) | 1.3 (0.05) | 0.3 |
| a pair, half `portal_view_scale` | 2 | 1.7 | 1.2 | 0.3 |
| a pair, `portal_view_rate` 2 | 2 | 2.0 | 0.8 | 0.2 |
| a pair, each in the other | 4 | 6.2 | 2.4 | 0.9 |
| two pairs | 4 | 6.3 | 2.4 | 0.9 |
| four pairs | 4 | 6.6 | 2.5 | 0.9 |
| four pairs, `portal_views_most` 8 | 8 | 12.5 | 4.6 | 2.3 |
| sixteen pairs shut | 0 | 0.5 (0.05) | 0.0 (0.05) | 0.0 |
| sixteen pairs open behind the camera | 0 | 0.1 (0.08) | 0.1 (0.09) | 0.0 |

A view costs what a camera does, so views are what's capped. The first lines' tenths are the measure's own noise.

In a headset, `xr_perf_portals` (2026-12-25, the simulator, each eye 432 by 864, release, the same room, no vsync): milliseconds a frame over
none in view. Each view is drawn twice, once an eye.

| In view | Views | OpenGL, a 17ms frame | Vulkan, a 3ms frame | its gpu's | Vulkan, `--multiview` | its gpu's |
|---|---:|---:|---:|---:|---:|---:|
| none | 0 | 0 | 0 | 0 | 0 | 0 |
| one portal, its other behind you | 1 | 3.5 | 1.4 | 0.3 | 1.5 | 0.3 |
| two portals | 2 | 6.9 | 2.3 | 0.5 | 2.5 | 0.6 |
| two, half `portal_view_scale` | 2 | 4.6 | 2.5 | 0.6 | 2.5 | 0.5 |
| two, `portal_view_rate` 2 | 2 | 3.7 | 1.5 | 0.3 | 1.3 | 0.3 |
| two, as they come (three deep) | 4 | 12.3 | 4.6 | 1.2 | 4.9 | 1.5 |

OpenGL's on a slow gpu (the processor's own AMD Radeon graphics), Vulkan's on a fast one (an RTX 5080), where nearly all of it is the processor's
draw calls: a smaller picture helps the first and not the second. Under OpenGL's `--multiview` portals are their colour and cost nothing.

These are a desktop's, not a headset's: its eyes have several times the pixels, its processor and gpu are slower, and its frame at
90 Hz is 11.1ms. It's to be measured there.
If it's too much, the settings above are there to try: fewer views, less deep, half size, every second frame.

## What it can't do yet

- another realm: both of a pair are on one terrain ([ideas](../ideas/portals.md))
- XR: a hand's ray stops at a portal, and with OpenGL's multiview portals are only their colour
- light and sound don't come through, nor does an npc's path or its sight
- a portal's picture ends where the land streamed round its way out does (`portal_stream_far`)
- its settings but See Through Portals are launch arguments, not in Options

## Tests

`portal_walk`, `portal_town`, `portal_far`, `portal_saves`, `portal_dispose` and the `xr_` ones are [manual](../engine/tests.md#manual-tests), too long for CI: run them by name after
a change here. The rest are in the suite.

- `maths_quad3`: facing on any surface, through a pair and back, what counts as a crossing
- `portal_link`: pairs, relinking, destroying, lifetimes, closing, opening in
- `portal_traverse`: walking in, falling in, out of a floor, in at a ceiling and out of one, round and round between a
  floor and a ceiling, 60 metres a second, a blocked way out, a shut portal, beside one, and standing on the line
- `town_portal_pairs`, `town_portal_house`, `town_portal_places` (towns): which towns are paired and from both ends, the
  building round its portal each way, room for it in towns of every size that has one
- `map_portal_marker` (towns): a portal house on a map marked with a doorway, one off it not
- `portal_town` (the game): the first city's portal, walked through to the other town and back
- `portal_stream`: which of a pair loads the ground round it as a camera comes and goes
- `portal_skill` (skills): room for a portal, along its surface or none, on a ceiling, two casters' pairs apart, its
  surface dug away, a caster gone
- `portal_gone`: the wall is shut again to a body leaning into portals as they're destroyed
- `portal_views`: a portal's picture is pixel for pixel what a camera carried through by hand sees, on walls, floors,
  ceilings and slopes, and nothing behind the way out shows. Two facing each other, a view for each until the depth
- `portal_dispose`: textures, frame and render buffers back to what they were, its portals destroyed, their terrain or
  their camera gone, shut, or See Through Portals off
- `portal_walk` (the game): the skill shot by a player, seen through, walked through, a body half in, a villager through,
  a third shot moving the first to the floor and a fall into it out of the wall, the realm unloaded with the pair open;
  its pictures to look at
- `portal_save` (skills): a caster and its two written and read back twice, on no land, then on it; one of them gone
- `portal_saves` (the game): two opened, the game left and continued: the same two on their walls, and walked through
- `portal_far` (the game): a pair twenty chunks apart: the land there comes before the player, a little of it, then the
  rest, and the land it left goes
- `portal_layered`: none of the wall shows through a portal on it, a camera moving round it at the middle of the
  world, 500 and 2000 metres out. Manual
- `perf_portals` (the game): the table above
- `xr_portals`: each eye's picture of a portal is what that eye sees carried through by hand, the other eye's is told apart;
  far out, three deep, and See Through Portals off and on
- `xr_portal_walk`: a headset's player through a portal by the stick, by leaning in and back, and down a floor's out of a wall
- `xr_perf_portals` (the game): the headset's table
- `maths_clip`: planes through matrices, a near plane laid on any plane
- `portal_split`: a mesh half through shows both halves, they add up to the whole and neither shows behind its portal
