// Multiview targets (GL_OVR_multiview2, doc/plans/multiview.md): a 2 layer colour texture array (a headset's
//  swapchain image, or the simulator's own) and a 2 layer depth, drawn by one pass (zox_gpu_views_bind), or a layer
//  alone (zox_gpu_views_layer: an eye's post processing, its lids)
typedef void (*zox_gl_multiview_attach)(GLenum target, GLenum attachment, GLuint texture, GLint level, GLint base, GLsizei count);
static zox_gl_multiview_attach zox_gl_framebuffer_texture_multiview = NULL;
// glCopyImageSubData (gles 3.2, gl 4.3): a layer copied texel for texel, colour, depth and mask (the Quest's blit into an
//  array's layer wrote nothing, its eyes alone a black or noise eye), else 0: the blits
typedef void (*zox_gl_copy_image)(GLuint src, GLenum src_target, GLint src_level, GLint src_x, GLint src_y, GLint src_z,
    GLuint dst, GLenum dst_target, GLint dst_level, GLint dst_x, GLint dst_y, GLint dst_z, GLsizei width, GLsizei height,
    GLsizei depth);
static zox_gl_copy_image zox_gl_copy_image_sub_data = NULL;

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
    zox_gl_copy_image_sub_data = (zox_gl_copy_image) zox_gl_proc("glCopyImageSubData");
    zox_log("[multiview] %s", zox_gpu_multiview ? "on: both eyes in one pass" : "no glFramebufferTextureMultiviewOVR");
}

// a 2 layer array, levels its mips (bloom's), read nearest (a depth, a mask) or linear (a colour)
static inline GLuint zox_gpu_views_texture_levels(int2 size, GLenum format, int levels, byte linear) {
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D_ARRAY, texture);
    glTexStorage3D(GL_TEXTURE_2D_ARRAY, levels, format, size.x, size.y, 2);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, !linear ? GL_NEAREST : levels > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, linear ? GL_LINEAR : GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
    return texture;
}

static inline GLuint zox_gpu_views_texture(int2 size, GLenum format) {
    return zox_gpu_views_texture_levels(size, format, 1, 0);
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

// an offscreen views target (xr's eye targets, src/xr/fun/eye_target.c): both eyes drawn into its own 2 layer colour
//  (bytes or half floats), depth and outline mask (rg32ui, colour attachment 1), each layer then copied into an eye's
//  own 2D target for its post pass to read
typedef struct {
    zox_gpu_views views;
    GLuint color;
    GLuint mask;
    GLuint reads[2];    // each layer's colour, mask and depth, read by the copies
    byte hdr;
    byte mips;          // its colour's mips (bloom's), made after it's drawn (zox_gpu_views_offscreen_mips)
} zox_gpu_views_offscreen;

void zox_gpu_views_offscreen_dispose(zox_gpu_views_offscreen* target) {
    if (target->color) {
        glDeleteTextures(1, &target->color);
        glDeleteTextures(1, &target->mask);
        glDeleteFramebuffers(2, target->reads);
    }
    zox_gpu_views_dispose(&target->views);
    *target = (zox_gpu_views_offscreen) { 0 };
}

static inline void zox_gpu_views_offscreen_create(zox_gpu_views_offscreen* target, int2 size, byte hdr, byte mips) {
    zox_gpu_views_create(&target->views, size);
    target->hdr = hdr;
    target->mips = mips;
    int levels = 1;
    while (mips && (size.x >> levels) > 0 && (size.y >> levels) > 0) {
        levels++;
    }
    target->color = zox_gpu_views_texture_levels(size, hdr ? GL_RGBA16F : GL_RGBA8, levels, 1);
    target->mask = zox_gpu_views_texture(size, GL_RG32UI);
    glGenFramebuffers(2, target->reads);
    for (byte i = 0; i < 2; i++) {
        glBindFramebuffer(GL_FRAMEBUFFER, target->reads[i]);
        glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, target->color, 0, i);
        glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, target->mask, 0, i);
        glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, target->views.depth, 0, i);
    }
    zox_gpu_views_bind(&target->views, target->color);
    zox_gl_framebuffer_texture_multiview(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, target->mask, 0, 0, 2);
    const GLenum buffers[2] = { GL_COLOR_ATTACHMENT0, GL_NONE };    // the mask only by outlined models'
    glDrawBuffers(2, buffers);
}

// made (again for another size or format)
void zox_gpu_views_offscreen_make(zox_gpu_views_offscreen* target, int2 size, byte hdr, byte mips) {
    if (target->color && (!int2_equals(target->views.size, size) || target->hdr != hdr || target->mips != mips)) {
        zox_gpu_views_offscreen_dispose(target);
    }
    if (!target->color) {
        zox_gpu_views_offscreen_create(target, size, hdr, mips);
    }
}

// made and bound: both layers drawn from here
void zox_gpu_views_offscreen_bind(zox_gpu_views_offscreen* target, int2 size, byte hdr, byte mips) {
    zox_gpu_views_offscreen_make(target, size, hdr, mips);
    zox_gpu_views_bind(&target->views, target->color);
}

// a layer's colour, depth and mask copied into fbo (an eye's target: its size and formats)
void zox_gpu_views_offscreen_copy(const zox_gpu_views_offscreen* target, byte layer, guint fbo) {
    const int2 size = target->views.size;
    const GLenum colors[2] = { GL_COLOR_ATTACHMENT0, GL_NONE };
    const GLenum masks[2] = { GL_NONE, GL_COLOR_ATTACHMENT1 };
    zox_gpu_views_bound = NULL;     // drawn (its depth kept: copied)
    glBindFramebuffer(GL_READ_FRAMEBUFFER, target->reads[layer]);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fbo);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glDrawBuffers(2, colors);
    glBlitFramebuffer(0, 0, size.x, size.y, 0, 0, size.x, size.y, GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT, GL_NEAREST);
    glReadBuffer(GL_COLOR_ATTACHMENT1);
    glDrawBuffers(2, masks);
    glBlitFramebuffer(0, 0, size.x, size.y, 0, 0, size.x, size.y, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glDrawBuffers(2, colors);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, zox_gpu_default_fbo);
}

// drawn: its colour's mips made (bloom reads them), the views unbound
void zox_gpu_views_offscreen_mips(zox_gpu_views_offscreen* target) {
    zox_gpu_views_bound = NULL;
    glBindFramebuffer(GL_FRAMEBUFFER, zox_gpu_default_fbo);
    if (target->mips) {
        glBindTexture(GL_TEXTURE_2D_ARRAY, target->color);
        glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
        glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
    }
}

// its colour, depth and mask on texture units 0, 1 and 2, for the eyes' one post pass (eye_pass.frag), or unbound
void zox_gpu_views_offscreen_read(const zox_gpu_views_offscreen* target) {
    const GLuint textures[3] = { target ? target->color : 0, target ? target->views.depth : 0, target ? target->mask : 0 };
    for (byte i = 0; i < 3; i++) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D_ARRAY, textures[i]);
    }
    glActiveTexture(GL_TEXTURE0);
}

// a layer of from copied into a layer of to (each eye drawn alone into from's both, multiview's reference)
void zox_gpu_views_offscreen_copy_layer(const zox_gpu_views_offscreen* from, byte layer, const zox_gpu_views_offscreen* to, byte to_layer) {
    if (!zox_gl_copy_image_sub_data) {
        zox_gpu_views_offscreen_copy(from, layer, to->reads[to_layer]);
        return;
    }
    zox_gpu_views_bound = NULL;
    glBindFramebuffer(GL_FRAMEBUFFER, zox_gpu_default_fbo);
    const int2 size = from->views.size;
    const GLuint images[3][2] = { { from->color, to->color }, { from->views.depth, to->views.depth }, { from->mask, to->mask } };
    for (byte i = 0; i < 3; i++) {
        zox_gl_copy_image_sub_data(images[i][0], GL_TEXTURE_2D_ARRAY, 0, 0, 0, layer, images[i][1], GL_TEXTURE_2D_ARRAY, 0,
            0, 0, to_layer, size.x, size.y, 1);
    }
}
