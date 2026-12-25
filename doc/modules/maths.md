# Maths

Vectors, matrices, quaternions, planes and bounds, `src/maths`. It depends on no other module, and pure maths made for a
feature goes in it, under a general name, with its test.

## Far from the middle of the world

A `float` keeps about 7 digits, whatever its size. The bigger a coordinate, the coarser its steps:

| Metres from the middle | A float's step there |
|---:|---:|
| 1 | 0.0001 mm |
| 100 | 0.008 mm |
| 500 | 0.03 mm |
| 2000 | 0.12 mm |
| 8000 | 0.5 mm |
| 100000 | 8 mm |

Small, but maths done with big coordinates keeps that error when its answer is a small number. A tenth of a millimetre
is nothing to a position, and far too much for depth.

### Depth

- Depth is how far ahead a point is, squeezed into 0 to 1. The near plane is 3 mm off (`camera_near_distance`), so nearly
  all of that goes to the first metre: at 3 metres a centimetre is about 56 of a 24 bit buffer's steps, at 15 metres 2, at 60
  a seventh of one
- A matrix works out clip `z` and `w` apart. Out in the world each rounds by the coordinates' size, not the same way, and
  depth is the one over the other: the error is a few hundred steps at 500 metres out, over a thousand at 2000
- Two things with a matrix each (a wall's chunk and a portal on it, a sign's board and its words) get errors of their own.
  The whole of one swaps with the other as the camera moves: it flickers

How often a wall came before what's a centimetre off it (2026-12-25, both by floats as the engine does it, drawn 4 steps
nearer as `zox_gpu_layered_begin` does, not counting its slope):

| Metres from the middle | Seen from 3 m | 8 m | 15 m | 30 m |
|---:|---:|---:|---:|---:|
| 0 | 0% | 0% | 0% | 0% |
| 100 | 0% | 2% | 2% | 0% |
| 500 | 20% | 33% | 33% | 26% |
| 2000 | 41% | 45% | 45% | 43% |
| 2000, depth from w | 0% | 0% | 0% | 0% |

### Depth from w

- Clip `z` is only a sum of clip `x`, `y` and `w`: `float4x4_depth_from_w(projection)` gives what to multiply them by. One
  rounded number then says how far ahead a point is, and depth follows it, so two things can't swap by rounding
- Every 3D vertex shader does it, in `zox_eye` ([view.glsl](../../res/shaders/view.glsl), `zox_depth`). A new one ends
  `gl_Position = zox_eye(mvp * position)` and has it. It holds for a tilted near plane too (a portal's view)
- The step or so that's left is `zox_gpu_layered_begin`'s: things lying on a surface are drawn a few steps nearer
- Not for a projection without perspective, nor both eyes in one pass: there the eye's projection comes after the head's
  view, with nothing big left in it

### Writing maths that holds far out

- Subtract first: work from an offset (`float3_sub(point, camera)`), not from two world positions through a matrix each
- Compare two things by one calculation, not two that should agree
- A bigger gap or nudge only moves where it starts to show: at 2000 metres out it takes a quarter of a metre
- Test it at 500 and 2000 metres, not only at the middle. Everything passes there

## Tests

- `maths_clip`: planes through matrices, a near plane laid on any plane, depth from w two kilometres out
- `portal_layered`, `ui3_layered` ([manual](../engine/tests.md#manual-tests)): a portal and a 3D ui on a wall, a camera
  moving round them at the middle, 500 and 2000 metres out
