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
  need single view twins; none are drawn in a headset now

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
