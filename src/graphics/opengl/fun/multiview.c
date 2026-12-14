// Multiview targets (GL_OVR_multiview2, doc/plans/multiview.md): a 2 layer colour texture array (a headset's
//  swapchain image, or the simulator's own) and a 2 layer depth, drawn by one pass (zox_gpu_views_bind), or a layer
//  alone (zox_gpu_views_layer: an eye's post processing, its lids)
typedef void (*zox_gl_multiview_attach)(GLenum target, GLenum attachment, GLuint texture, GLint level, GLint base, GLsizei count);
static zox_gl_multiview_attach zox_gl_framebuffer_texture_multiview = NULL;

typedef struct {
    GLuint fbo;         // both layers, as views
    GLuint layers[2];   // each layer alone
    GLuint depth;       // its 2 layer depth
    GLuint color;       // the colour array attached now
    int2 size;
} zox_gpu_views;

zox_gpu_views* zox_gpu_views_bound = NULL;  // the target being drawn (its layers bound by the eyes' overlays)

static inline void* zox_gl_proc(const char* name) {
#ifdef zox_android
    return (void*) eglGetProcAddress(name);
#elif defined(zox_sdl)
    return (void*) SDL_GL_GetProcAddress(name);
#else
    (void) name;
    return NULL;
#endif
}

// once, before any shader compiles: on if asked for and the context has GL_OVR_multiview2 (ES 3 or GL 3.3 up)
void zox_gpu_multiview_start() {
    static byte started = 0;
    if (started) {
        return;
    }
    started = 1;
    const char* version = (const char*) glGetString(GL_VERSION);
    const byte es3 = version && strstr(version, "OpenGL ES ") && version[10] >= '3';
    const byte gl3 = version && !strstr(version, "OpenGL ES") && version[0] >= '3';
    if (!zox_gpu_multiview_wanted || !(es3 || gl3) || !zox_gpu_extension_supported("GL_OVR_multiview2")) {
        if (zox_gpu_multiview_wanted) {
            zox_log("[multiview] not supported [%s], each eye drawn alone", version ? version : "?");
        }
        return;
    }
    zox_gl_framebuffer_texture_multiview = (zox_gl_multiview_attach) zox_gl_proc("glFramebufferTextureMultiviewOVR");
    zox_gpu_multiview = zox_gl_framebuffer_texture_multiview != NULL;
    zox_log("[multiview] %s", zox_gpu_multiview ? "on: both eyes in one pass" : "no glFramebufferTextureMultiviewOVR");
}

static inline GLuint zox_gpu_views_texture(int2 size, GLenum format) {
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D_ARRAY, texture);
    glTexStorage3D(GL_TEXTURE_2D_ARRAY, 1, format, size.x, size.y, 2);
    glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
    return texture;
}

// its fbos and depth, sized (again if resized)
void zox_gpu_views_create(zox_gpu_views* views, int2 size) {
    if (views->fbo && int2_equals(views->size, size)) {
        return;
    }
    if (views->depth) {
        glDeleteTextures(1, &views->depth);
    } else {
        glGenFramebuffers(1, &views->fbo);
        glGenFramebuffers(2, views->layers);
    }
    views->size = size;
    views->depth = zox_gpu_views_texture(size, GL_DEPTH_COMPONENT24);
    views->color = 0;
}

void zox_gpu_views_dispose(zox_gpu_views* views) {
    if (views->fbo) {
        glDeleteFramebuffers(1, &views->fbo);
        glDeleteFramebuffers(2, views->layers);
        glDeleteTextures(1, &views->depth);
    }
    *views = (zox_gpu_views) { 0 };
}

// both layers bound as views, color a 2 layer texture array (attached again only when it changes)
void zox_gpu_views_bind(zox_gpu_views* views, GLuint color) {
    glBindFramebuffer(GL_FRAMEBUFFER, views->fbo);
    if (views->color != color) {
        views->color = color;
        zox_gl_framebuffer_texture_multiview(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, color, 0, 0, 2);
        zox_gl_framebuffer_texture_multiview(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, views->depth, 0, 0, 2);
        for (byte i = 0; i < 2; i++) {
            glBindFramebuffer(GL_FRAMEBUFFER, views->layers[i]);
            glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, color, 0, i);
        }
        glBindFramebuffer(GL_FRAMEBUFFER, views->fbo);
    }
    zox_gpu_views_bound = views;
}

// one eye's layer alone (no depth), or both again (layer 2)
void zox_gpu_views_layer(byte layer) {
    if (zox_gpu_views_bound) {
        glBindFramebuffer(GL_FRAMEBUFFER, layer < 2 ? zox_gpu_views_bound->layers[layer] : zox_gpu_views_bound->fbo);
    }
}

// done drawing: its depth not kept (a tiled gpu never writes it out)
void zox_gpu_views_end() {
    if (zox_gpu_views_bound) {
        glBindFramebuffer(GL_FRAMEBUFFER, zox_gpu_views_bound->fbo);
        const GLenum depth = GL_DEPTH_ATTACHMENT;
        glInvalidateFramebuffer(GL_FRAMEBUFFER, 1, &depth);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, zox_gpu_default_fbo);
    zox_gpu_views_bound = NULL;
}

// a layer copied to the bound draw framebuffer at position (the simulator's window halves)
void zox_gpu_views_blit(const zox_gpu_views* views, byte layer, int2 position) {
    glBindFramebuffer(GL_READ_FRAMEBUFFER, views->layers[layer]);
    glBlitFramebuffer(0, 0, views->size.x, views->size.y, position.x, position.y,
        position.x + views->size.x, position.y + views->size.y, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
}

// the simulator's colour array, made for its size
GLuint zox_gpu_views_color(int2 size) {
    return zox_gpu_views_texture(size, GL_RGBA8);
}
