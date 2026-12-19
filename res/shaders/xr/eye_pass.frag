// a headset's eyes' post pass in one multiview pass (src/xr/fun/eye_target.c): the desktop's, reading each eye's
//  layer of the eyes' 2 layer target (zox_views_pass); without multiview the same as render_texture_rgb.frag
#define zox_views_pass
#include "../render_texture_rgb.frag"
