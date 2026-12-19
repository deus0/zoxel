// multiview (doc/plans/multiview.md): both XR eyes drawn in one pass, chosen once at startup before any shader
//  compiles (zox_gpu_multiview_start: opengl's GL_OVR_multiview2, vulkan's multiview feature), else each eye drawn alone
// asked for: --multiview (android: debug.zoxel.multiview 1); on for a vulkan headset's build (tried on the Quest)
#if defined(zox_android) && defined(zox_xr) && defined(zox_vulkan)
byte zox_gpu_multiview_wanted = 1;
#else
byte zox_gpu_multiview_wanted = 0;
#endif
byte zox_gpu_multiview = 0;         // on: shaders pick their eye's matrix by the view drawn (view.glsl zox_eye)

// before a shader's precision line (an #extension can't come after it): the extension and zox_multiview; vulkan's
//  view index is gl_ViewIndex (GL_EXT_multiview)
static inline const char* zox_gpu_multiview_header() {
    if (!zox_gpu_multiview) {
        return "";
    }
#ifdef zox_vulkan
    return "#extension GL_EXT_multiview : require\n#define zox_view_index gl_ViewIndex\n#define zox_multiview\n";
#else
    return "#extension GL_OVR_multiview2 : require\n#define zox_multiview\n";
#endif
}

// a vertex shader drawing both views says so on gl (its view count); vulkan's pass says it (its view mask)
static inline const char* zox_gpu_multiview_vertex() {
#ifdef zox_vulkan
    return "";
#else
    return "layout(num_views = 2) in;\n";
#endif
}

#if defined(zox_opengl) && !defined(zox_gles2) && !defined(zox_web)
    #define zox_multiview_gl    // its gl (graphics/opengl/fun/multiview.c): gles 3 and gl 3.3 up, not webgl
#endif
// a 2 layer offscreen target both views draw into and its arrays read (zox_gpu_views_offscreen: xr's eyes' post
//  processing in one pass): gl's (opengl/fun/multiview.c) and vulkan's (vulkan/fun/views.c)
#if defined(zox_multiview_gl) || defined(zox_vulkan)
    #define zox_multiview_offscreen
#endif
#if defined(zox_multiview_gl)
#elif defined(zox_vulkan)
void zox_gpu_multiview_start();         // graphics/vulkan/fun/device.c
void zox_gpu_views_layer(byte layer);   // graphics/vulkan/fun/external.c
#else
static inline void zox_gpu_multiview_start() { }
static inline void zox_gpu_views_layer(byte layer) { (void) layer; }
#endif
