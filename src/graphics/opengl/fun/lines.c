// Lines

static inline void zox_gpu_line_thickness(float thickness) {
    glLineWidth(thickness);
}

static inline void zox_gpu_render_lines(gsizei length) {
    glDrawArrays(GL_LINES, 0, length);
    zox_gpu_drew(length, 1);
}

// one line per instance, 2 vertices each (glDrawArraysInstanced)
static inline void zox_gpu_render_lines_instanced(gsizei count) {
    glDrawArraysInstanced(GL_LINES, 0, 2, count);
    zox_gpu_drew(2, count);
}
