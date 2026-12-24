// a render camera's buffers drawing into a texture, made as big: its format the settings' (hdr.c), with alpha if it needs it
static inline void render_camera_set_texture(guint fbo, guint rbo, guint texture, int2 size, byte is_alpha) {
    set_render_texture_gpu(texture, size, is_alpha);
    zox_gpu_fbo_to_texture(fbo, texture);
    zox_gpu_set_rbo_size(rbo, size);
}
