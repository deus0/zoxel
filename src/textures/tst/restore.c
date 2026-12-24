// tst: texture_restore, a texture's pixels come back after the gpu is lost (android's lost context, a minimized app):
//  rendering remakes its TextureGPULink empty, textures refills it (gpu_restore_textures_event, TextureDirty)
//  - one 4x4 rgba texture with known pixels, uploaded, read back (a framebuffer, gles too), disposed, restored, read back
//  - the links and live counts (rendering's gpu_restore) can't tell a remade texture that was never refilled
//  - opengl only, an app test (a gpu context, no game)
#ifdef zox_opengl
#define zox_tst_tr_size 4
byte zox_tst_tr_stage = 0;
int zox_tst_tr_frames = 0;
entity zox_tst_tr_texture = 0;
byte zox_tst_tr_uploaded = 0, zox_tst_tr_disposed = 0, zox_tst_tr_relinked = 0, zox_tst_tr_dirtied = 0, zox_tst_tr_restored = 0;

// whether the texture's gpu pixels are its TextureData
static byte zox_tst_tr_read_back(ecs* world, entity e) {
    const guint id = zox_getv(e, TextureGPULink);
    const TextureData* data = zox_get(e, TextureData);
    if (!id || !data || data->length != zox_tst_tr_size * zox_tst_tr_size) {
        return 0;
    }
    GLint previous = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previous);
    GLuint fbo = 0;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, id, 0);
    color pixels[zox_tst_tr_size * zox_tst_tr_size] = { 0 };
    byte same = 0;
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE) {
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, zox_tst_tr_size, zox_tst_tr_size, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        same = !memcmp(pixels, data->value, sizeof(pixels));
    }
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint) previous);
    glDeleteFramebuffers(1, &fbo);
    return same;
}

static entity zox_tst_tr_spawn(ecs* world) {
    const entity e = zox_new();
    TextureData data = { 0 };
    initialize_TextureData(&data, zox_tst_tr_size * zox_tst_tr_size);
    for (int i = 0; i < data.length; i++) {
        data.value[i] = (color) { (byte) (i * 16), (byte) (255 - i * 8), (byte) (i * 5 + 7), 255 };
    }
    zox_set_ptr(e, TextureData, data);
    dispose_TextureData(&data);
    zox_setv(e, TextureSize, int2_single(zox_tst_tr_size));
    zox_setv(e, TextureGPULink, spawn_gpu_texture_buffer());
    zox_add(e, TextureDirty);
    return e;
}

byte zox_tst_texture_restore_ready(ecs* world) {
    zox_tst_tr_frames++;
    zox_tst_progress(zox_tst_tr_stage * 1000 + zox_tst_tr_frames);
    const entity e = zox_tst_tr_texture;
    switch (zox_tst_tr_stage) {
        case 0:
            zox_tst_waiting = "rendering";
            if (!rendering || !zox_valid(main_app) || !zox_has(main_app, ShadersReady)) {
                return 0;
            }
            zox_tst_tr_texture = zox_tst_tr_spawn(world);
            break;
        case 1:
            // uploads are rate limited: waits on its TextureDirty going, up to a second
            zox_tst_waiting = "its first upload";
            if (zox_has(e, TextureDirty) && zox_tst_tr_frames < 60) {
                return 0;
            }
            zox_tst_tr_uploaded = zox_tst_tr_read_back(world, e);
            opengl_dispose_resources(world);
            zox_tst_tr_disposed = !zox_getv(e, TextureGPULink);
            break;
        case 2:
            opengl_restore_resources(world);
            zox_tst_tr_relinked = zox_getv(e, TextureGPULink) != 0;
            zox_tst_tr_dirtied = zox_has(e, TextureDirty);
            break;
        default:
            zox_tst_waiting = "its upload after the restore";
            if (zox_has(e, TextureDirty) && zox_tst_tr_frames < 60) {
                return 0;
            }
            zox_tst_tr_restored = zox_tst_tr_read_back(world, e);
            zox_delete(e);
            return 1;
    }
    zox_tst_tr_stage++;
    zox_tst_tr_frames = 0;
    return 0;
}

void zox_tst_texture_restore_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_tr_uploaded, "its pixels didn't read back as its data once uploaded");
    zox_tst_check(zox_tst_tr_disposed, "disposed, it kept its gpu texture");
    zox_tst_check(zox_tst_tr_relinked, "restored, it has no gpu texture");
    zox_tst_check(zox_tst_tr_dirtied, "restored, it wasn't marked to upload again (TextureDirty)");
    zox_tst_check(zox_tst_tr_restored, "restored, its pixels aren't its data (remade, never refilled)");
}

void zox_tsts_texture_restore() {
    zox_tst_add("texture_restore", zox_tst_texture_restore_ready, zox_tst_texture_restore_check, 30);
    zox_tst_set_args("texture_restore", "--window 64x64");
    zox_tst_set_setup("texture_restore", zox_tst_renderer_setup_or(NULL), 1);
    zox_tst_set_app("texture_restore");
}
#else
void zox_tsts_texture_restore() { }
#endif
