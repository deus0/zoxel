// setting "Camera Outlines", --outlines / --nooutlines: outlined models on render cameras (doc/features/outlines.md)
byte zox_camera_outlines = 1;
// setting "Tonemap", --tonemap <n>: how a render camera's colours past 1 come back to the screen's, 0 clamp (as
//  before hdr), 1 soft shoulder (the default), 2 filmic (doc/plans/hdr.md, res/shaders/render_texture_rgb.frag tone())
byte zox_tonemap = 1;    // soft by default (2026-11-28)
// setting "Bloom", --bloom / --nobloom: colours past white glow into their surroundings, what's past 1 in the view's
//  mips added by zox_bloom_strength (doc/plans/hdr.md); colours under white add nothing
byte zox_bloom = 1;
float zox_bloom_strength = 1.0f;
// setting "Noise": the grain over the whole picture, 0 to 1, added in the render_texture frags (noise uniform)
float zox_noise_strength = 0.1f;
// setting "Vignette": the view's edges darkened (a camera's CameraVignette, eased by the player's state), off none
byte zox_vignette = 1;
// setting "HDR" in xr: a headset's images are sdr, so the eyes' colours kept past white in half floats (the tonemap
//  and bloom read them; they ask for half floats themselves too), xr/fun/eye_target.c
byte zox_xr_hdr = 0;
// the game view's render texture: rgb (no alpha to blend or keep); rgba was used while the rgb shader's vec3 output
// left alpha undefined and the view drew black on gl
byte zox_game_render_texture_alpha = 0;
