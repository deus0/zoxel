# Portals

Two places joined: what goes in one comes out of the other. `src/portals`; it knows nothing of what opens them.

## A portal

- A flat rectangle on a surface, `Size2` wide and high (metres), coloured by its `Color`
- Its `Rotation3D`: +z out of the surface, +y up it. `quaternion_from_normal_up(normal, up)` makes one for any surface:
  give it the world's up on a wall, the way its maker faces on a floor or a ceiling
- `spawn_portal(world, prefab_portal, terrain, point, rotation, size, color, lifetime)`: `portal_surface_offset` off
  the surface, so the two don't flicker. It goes with its terrain; `lifetime` in seconds, 0 for permanent

## Pairs

- `PortalLink`, a link each way. `portals_link(world, a, b)` opens a pair and shuts whichever they led to before,
  `portals_unlink` shuts one, and a destroyed portal shuts its other
- A portal without a link is shut
- Nothing else is stored about the pair: the way through is worked out from where both are now, so either can move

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
   more than going in did (`portal_lead`), so a body standing in a portal doesn't flicker between the two

`PortalTraversed` is an event on the body, for whoever cares it went through.

## Seeing through

`portal_views_system` gives a camera a view of its own past each portal it looks at (`PortalView`, `PortalViewer`): a
camera at the same place to the way out as the first is to the way in, with its lens. It draws first (`CameraEarly`,
[cameras](cameras.md)) into a texture, and the portal shows each pixel the point of that picture behind it, so it lines up
from anywhere.

- It's clipped at the way out (`CameraClip`): the wall it's on, and what's behind, isn't in the way
- Only for open portals in view, seen from the front, nearer than `portal_view_distance` (48m), a camera's nearest
  `portal_views_most` (4). Else a portal is its colour, turning slowly
- In a view portals are their colour too: no portals in portals in portals, nor a texture drawn while it's read. In XR
  as well, for now
- `portal_view_scale` its resolution to the screen's, `portal_view_rate` frames to a picture (it stays lined up between,
  a picture keeps the matrix it was drawn with). All four are launch arguments ([commands](../engine/commands.md))
- A view not wanted stops drawing at once, and goes with its texture after 5 seconds, or with its portal or its camera

## Bodies half through

A body in a portal shows on both sides. While it has a way in (its `ColliderHole`), it and each mesh under it, what it
holds too, have a `MeshSplit` (rendering3, `mesh_split_set`): the matrix that carries it to the other side, and a plane on
each. Its meshes draw twice, where they are and carried, each cut at its own portal's plane in the shader (`split_plane`),
so the two halves make one body. Whole meshes draw as before, their plane zero. Chunk culling doesn't hide a split mesh:
its other half may be in view.

## Tests

- `maths_quad3`: facing on any surface, through a pair and back, what counts as a crossing
- `portal_link`: pairs, relinking, destroying, lifetimes
- `portal_traverse`: walking in, falling in, out of a floor, 60 metres a second, a blocked way out, a shut portal, beside
  one, and standing on the line
- `portal_gone`: the wall is shut again to a body leaning into portals as they're destroyed
- `portal_views`: a portal's picture is pixel for pixel what a camera carried through by hand sees, on walls, floors,
  ceilings and slopes, and nothing behind the way out shows
- `maths_clip`: planes through matrices, a near plane laid on any plane
- `portal_split`: a mesh half through shows both halves, they add up to the whole and neither shows behind its portal
