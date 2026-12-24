# Quads over a model's faces
Proposal, 2026-12-24. Small quads that lie on a voxel model's faces, spread over them and move by forces, one system
for anything that wants them. First use is a hit on an npc: they start at the voxel hit and ripple out.

## How it works
- A quad is a particle (`prefab_particle3_quad`, [particles.md](../modules/particles.md)): instanced, lit, in the model's own
  colours or a given one, gone after its time. The model is a plain vox or a body with a skeleton
- It rests on one voxel's face, a little off it, turned as the face is. On a body it follows that voxel's bone
- A wave starts at a voxel and goes from face to face over the surface, never through the body, so it bends round an arm. A
  quad is made as the wave reaches its face
- Physics moves them. The wave pushes each off its face with a force, a spring pulls it back, drag settles it. A push past a
  limit tears it loose, then gravity and the ground have it. No position or velocity is set by hand
- A wave runs either way: out from a voxel (a hit), or in towards one, held as long as it is fed (a boss charging a cannon)
- The caller gives data only: the model, the voxel, the push, how far it goes, how many quads at most, colours, time

## Uses
Hits on npcs and players, a boss charging a shot, blocks breaking, burning and poison, healing, frost, a level up, things appearing and going.
Landing dust is loose from the start, so it stays an ordinary burst.

## Steps, each with its test
1. The faces round a voxel, nearest first along the surface, read from the octree (a cube, an L shape, a thin wall)
2. A quad resting on a face, following its model as it moves and turns, then a bone
3. The wave, spring and tearing, the same at 10, 30 and 60 fps
4. Npc hits, with pictures to judge the look
5. A charge, the wave running in and held, to show it is shared

## To watch
- A big hit on a detailed body has thousands of faces: the most a wave may make is the caller's number
- Quads past that are left out by distance, not at random, so the ripple keeps its edge
