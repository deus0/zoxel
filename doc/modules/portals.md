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

## Tests

- `maths_quad3`: facing on any surface, through a pair and back, what counts as a crossing
- `portal_link`: pairs, relinking, destroying, lifetimes
