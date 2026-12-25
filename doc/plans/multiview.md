# Multiview: both XR eyes in one pass

A Quest 3 at 90 Hz has 11.1ms a frame; the frame was one thread of ~13.7ms (doc/engine/experiments.md), each eye
re-running every draw (~4ms cpu each). Multiview draws the world once, the gpu writing both eyes.

## How

- **GL_OVR_multiview2** (OpenGL ES 3 on the Quest): the draw framebuffer is a 2 layer texture array
  (`glFramebufferTextureMultiviewOVR`), each draw runs once per layer, `gl_ViewID_OVR` the layer
- **chosen once at startup**, before any shader compiles (`zox_gpu_multiview`): asked for by a headset's GL eyes, or
  `--multiview` (the simulator), on only with the extension (and ES 3 shaders); else the per eye path, unchanged
  (desktop simulator by default, Vulkan, older runtimes)
- **one 2 layer swapchain** (arraySize 2) on OpenXR, each eye's projection view its layer (imageArrayIndex); one
  depth texture array of our own, invalidated after the frame (the tiled gpu never writes it out)
- **the simulator** draws into its own 2 layer target, each layer blitted to its half of the window (for tests)

## Shaders: one matrix split in two

- C keeps uploading `model * render_camera_matrix`; in a multiview pass render_camera_matrix is the head's view
  (the world to between the eyes, no projection), the same for both eyes
- each 3D vertex shader ends `gl_Position = zox_eye(mvp * position)`: view.glsl defines `zox_eye(p)` as `(p)`, or
  with multiview as `eye_projections[gl_ViewID_OVR] * p`, a RenderEyes block (std140, highp) of both eyes' head to
  clip matrices, their clip to view (the fog by direction) and their positions (height fog): `clip_to_view` and
  `camera_position` are macros onto them, so the fragment shaders aren't touched
- the multiview header (`#extension`, `zox_multiview`) goes before every shader's precision line (shd/fun/io.c,
  opengl/fun/compute.c); `layout(num_views = 2) in;` only into vertex shaders that call `zox_eye` (2D ones drawn
  into ui textures stay single view, a 2 view program can't draw into a 1 view framebuffer)
- a per eye pass with the multiview shaders (render textures, a test's reference) uploads identity eye projections

## Culling

- one frustum holding both eyes (`render_cull_matrix`, read through `render_view_cull()` by chunks, vox instances
  and 3D uis): the union of their angles, its apex moved back an eye distance so both eyes' apexes are inside

## What stays per eye

- the post processing (eye_post.c: vignette, water, fade) and the lids (eye_render.c), by each eye's view angles:
  each eye's layer bound alone (`zox_gpu_views_layer`), only while one of them shows
- the 3D uis after them are multiview again (their depth clear clears both layers)
- billboards and transparent sorting face the head, not each eye (a few cm)

## Not yet

- render cameras into textures (ui frames of 3D models) draw with the same programs: in a multiview run they'd
  need single view twins. A [portal](../modules/portals.md#in-a-headset)'s views are drawn in a headset: on Vulkan an eye at a time, its
  pipelines are made for either; on OpenGL they aren't drawn, the portal's its colour

## Vulkan

The shaders and C are shared with gl: view.glsl reads the view through `zox_view_index`, the eye matrices are the
RenderEyes block (vulkan/fun/ubo.c binds it as gl does); xr_render_views, the culling and the overlays don't know
the backend. Vulkan's own parts:

- **shaders**: graphics/dat/multiview.c's header, `GL_EXT_multiview` and `zox_view_index gl_ViewIndex`, no
  `num_views` layout (the render pass has the view count); draw programs (the gpu mesher's chunks) get it too
- **startup** (device.c): `zox_gpu_multiview_start` checks VkPhysicalDeviceMultiviewFeatures, enables it
- **passes** (external.c): a views pass (viewMask and correlationMask 0b11) beside each external pass, its targets'
  views 2 layer arrays; a pipeline's key has `views`, made against that pass; their dependencies match the frame
  pass's exactly (else pipelines aren't compatible)
- **per eye overlays**: `zox_gpu_views_layer` binds a layer's own single view framebuffer, 2 the views one again
- **openxr/vulkan.c**: one swapchain of 2 layers; the last eye ends the backend's frame (vulkan_frame_finish)
- **simulator** (views.c): a 2 layer image drawn in one pass, each layer copied to its half of the window
- tst xr_multiview passes on lavapipe, the head turned; on the headset it's off by default as gl's (--multiview)

## Headset findings and next steps

**Found on the Quest** (scripted head turns, `bash bsh/vr/quest.sh multiview [post]`):
- each eye alone (`views eyes`) crashed vulkan under multiview (no per eye swapchains): now each eye is bound at its
  own layer of the one image (`vulkan_bind_external_layer`, openxr/vulkan.c). Earlier comparisons shot the system's
  home view, not the app's (quest.sh now says so if the app stopped)
- gl's eyes can't be drawn alone into a layer (its programs draw 2 views): its reference draws each eye into its
  target (`xr_eye_targets_update`'s force), then the one multiview copy pass
- the same launch, post processing off: each eye alone and both in one pass match on both backends (RMSE 0.002-0.006
  vulkan, 0.010-0.021 gl, a 25 degree turn 0.2-0.25); the per eye matrices equal multiview's exactly (cpu)
- the world drawn huge and close in one gl run was that launch's random title realm, not multiview
- gl, post on, each eye alone: the app stopped once mid capture (no crash line in its log), not looked into
- post processing on (2026-12-19, both backends): the scene once into a 2 layer target (zox_gpu_views_offscreen:
  gl's opengl/fun/multiview.c, vulkan's views texture pass and layered textures, vulkan/fun/views.c), then one
  multiview pass (xr/eye_pass.frag) and one overlay draw (xr/eye_overlay); on lavapipe vulkan's one pass matches its
  old pass per eye to 5 pixels The fps log's `multiview passes [n]` (openxr/runtime.c) is 1.00 only while both eyes draw in one pass

**Main check: a fixture, not the game.** The colour cubes scene (control's `cubes`, no realm or terrain) at fixed
head poses, so every run is the same: each eye alone against both in one pass, post processing on and off, and the
log's multiview passes [1.00] while both draw. The game is checked last, once the fixture passes.

**Post processing in one multiview pass** (done on both backends, the Quest to check; the lids still a clear per
layer, only while the eyes close):
- (a) the eyes' targets as 2 layer arrays (colour, depth, the outline mask): xr/fun/eye_target.c, gl's
  graphics/opengl/fun/multiview.c, vulkan's views texture pass (fun/targets.c, its keys in fun/draw.c, dat/_.c)
- (b) eye_pass.vert and its fragment multiview, sampling the array at the view index: outlines (depth and mask),
  bloom's mips, the tonemap; render_texture_rgb.frag is shared with the desktop's post, the array reads behind a
  define (rendering/shd, xr/fun/eye_target.c xr_eye_target_pass)
- (c) the per eye overlays (vignette, water, fade: xr/fun/eye_post.c, the lids) in that one pass, each view's fov from
  the RenderEyes block; xr_render_both's per eye loop gone
- (d) its log: multiview passes counts the post pass too

**Capturing on the headset**: the xr test build installed (`bash bsh/android/build.sh zoxel --debug --tests --xr
--install`, `--vulkan` for vulkan), the headset muted and its battery checked, then `bash bsh/vr/quest.sh multiview
0` (post off) or `1` (on): shots in tst/vr/, the app's log in tst/vr/multiview.log, the RMSE of each pose printed;
it ends asleep. Remove files/control after a crash (`adb shell run-as org.zoxel.xr.debug rm -f files/control`): a
command left in it is read at the next launch.
