// Settings

// opengl es (android, tests): it has no line polygon offset, and point sizes are always the shader's
static inline byte zox_gpu_is_es() {
    return opengl_mode == zox_opengl_es;
}

static inline void zox_gpu_enable_culling() {
    glEnable(GL_CULL_FACE);
}

static inline void zox_gpu_disable_culling() {
    glDisable(GL_CULL_FACE);
}

// a y flipped projection's triangles wind clockwise (an XR eye's, flip_y), their fronts then clockwise
static inline void zox_gpu_front_clockwise(byte clockwise) {
    glFrontFace(clockwise ? GL_CW : GL_CCW);
}

static inline void zox_gpu_set_color_mask(byte is_color) {
    glColorMask(is_color, is_color, is_color, is_color);
}

static inline void zox_gpu_set_depth_mask(byte is_depth_mask) {
    if (is_depth_mask) {
        glDepthMask(GL_TRUE);
    } else {
        glDepthMask(GL_FALSE);
    }
}

static inline void zox_gpu_enable_depth_test() {
    glEnable(GL_DEPTH_TEST);
    // glDepthFunc(GL_LESS);
    glDepthFunc(GL_LEQUAL);
}

static inline void zox_gpu_disable_depth_test() {
    glDisable(GL_DEPTH_TEST);
}

static inline void zox_gpu_enable_blend() {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

// colours already times their alpha (uis: ui.frag)
static inline void zox_gpu_enable_blend_premultiplied() {
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
}

// what's drawn there times the colour (an XR eye's post: xr/fun/eye_post.c)
static inline void zox_gpu_enable_blend_multiply() {
    glEnable(GL_BLEND);
    glBlendFunc(GL_DST_COLOR, GL_ZERO);
}

static inline void zox_gpu_disable_blend() {
    glDisable(GL_BLEND);
}

static inline void zox_gpu_enable_polyoffset() {
    glEnable(GL_POLYGON_OFFSET_FILL);
}

static inline void zox_gpu_disable_polyoffset() {
    glDisable(GL_POLYGON_OFFSET_FILL);
}

static inline void zox_gpu_polyoffset(float a, float b) {
    glPolygonOffset(a, b);
}

static inline void zox_gpu_enable_polyoffset_lines() {
    if (!zox_gpu_is_es()) {
        glEnable(GL_POLYGON_OFFSET_LINE);
    }
}

static inline void zox_gpu_disable_polyoffset_lines() {
    if (!zox_gpu_is_es()) {
        glDisable(GL_POLYGON_OFFSET_LINE);
    }
}
