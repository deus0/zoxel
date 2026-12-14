# Physics

## Rotations

- bodies rotate, and their colliders rotate with them: a body's collision is its shape as it's turned
- rotational physics: bodies spin and tip from hits, pushes and contacts (angular velocity, torque about their centre
  of mass), settle onto their faces, and stand (characters held upright by their balance, not by ignoring rotation)

## Colliders

- realistic: a collider matches what's drawn as closely as we can afford; a turned box is an oriented box (its own
  axes)
- voxel to voxel: voxel bodies (characters, items, doors, chests) collide by their voxels against the terrain's
  blocks and each other's voxels, the best we can do (oriented boxes first, voxel shapes where it matters)
- a body fits where its shape fits: a 1 block wide body turned in a 1 block wide door slides through as its real
  footprint allows

## Bodies

- an active ragdoll: a body's bones are physical parts, each its own collider, joined by joints and driven toward the
  animated (or tracked, in XR) pose; contacts push and turn its parts, so it squeezes through a door shoulders first;
  limp when knocked out or dead: a ragdoll's fall is its death, no death animation; a body stays until looted, or two minutes
- joints: hinges (elbows, knees, fingers, doors: one axis, limits) and balls (shoulders, hips, neck: cone limits)
- balancers: a body held upright over its feet by torque and stepping, its centre of mass over its support; pushed
  hard enough it tips and falls
- stairs and steps are climbed by the feet: each foot lands on the step under it, the body rising as it takes its
  weight
- detail by distance: bodies near you are active ragdolls, further ones simpler, set by a simulation distance like the
  render distance
- clothes and worn gear (hats, capes, guards) are drawn but don't collide: a body's colliders are its parts, so a
  hat's brim never stops you at a doorway
- all from generation: bodies are procedural (parts, their voxels, their bones), so each part's collider, mass and
  joint (its type, axis and limits) come from what generated it, with no hand made physics per body

## Later

- per voxel contacts for tipping and rolling (a dropped item lands on a face, a cube rolls)
