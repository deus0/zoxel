// multiview (doc/plans/multiview.md): both XR eyes drawn in one pass, chosen once at startup before any shader
//  compiles (opengl's zox_gpu_multiview_start: GL_OVR_multiview2), else each eye drawn alone
byte zox_gpu_multiview_wanted = 0;  // asked for: a headset's GL eyes, or --multiview (the simulator)
byte zox_gpu_multiview = 0;         // on: shaders pick their eye's matrix by gl_ViewID_OVR (view.glsl zox_eye)

// before a shader's precision line (an #extension can't come after it): the extension and zox_multiview
static inline const char* zox_gpu_multiview_header() {
    return zox_gpu_multiview ? "#extension GL_OVR_multiview2 : require\n#define zox_multiview\n" : "";
}

#if defined(zox_opengl) && !defined(zox_gles2) && !defined(zox_web)
    #define zox_multiview_gl    // its gl (graphics/opengl/fun/multiview.c): gles 3 and gl 3.3 up, not webgl
#else
static inline void zox_gpu_multiview_start() { }
static inline void zox_gpu_views_layer(byte layer) { (void) layer; }
#endif
