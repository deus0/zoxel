// Types
zox_tag(Mesh);
zox_tag(RenderTexture);     // a ui quad showing what a camera drew (ui/render_textures spawns them)
// a render system that can be split across threads (vulkan records each part apart): its draws need no order
//  between its entities and it keeps no state across them (i.e. opaque chunks, not sorted see through ones)
zox_tag(RenderParallel);
zox_tag(Shader);
zox_tag(Material);
zox_tag(SingleMaterial);
zox_tag(RendererInstance);
zox_tag(VoxMesh);
zox_tag(ChunkMesh);
zox_tag(TransparentMesh);
zox_tag(TransparentMaterial);   // a see through material: the meshes linking it (MaterialLink) drawn blended at its Alpha   // drawn blended, after the solid ones (a water chunk mesh)
zox_tag(MeshTextureLink);
// a texture's colours: a mask's (TextureMask) drawn as it's drawn, the rest drawn into its pixels (textures' graphs)
zoxc_color(FillColor);
zoxc_color(OutlineColor);
// a mask, drawn once: its graph's fill red, outline green (texture_mask_base, shaded), coloured as it's drawn by its
//  FillColor and OutlineColor (ui.frag): their changes draw nothing
zox_tag(TextureMask);
#define texture_mask_base 180   // a mask's full fill or outline (red, green), shaded darker and lighter round it
zox_tag(MaskBackdrop);      // a mask on a dark backdrop (a text's letters, ui_text_backdrop): its outline colour behind
#define ui_text_backdrop 0.5f   // its backdrop's alpha
// a ui's mask uniform: 0 a texture, 1 a mask, 1 plus its backdrop's alpha a mask on a backdrop (view.glsl)
static inline float ui_mask_uniform(ecs* world, entity e) {
    return !zox_has(e, TextureMask) ? 0 : 1 + (zox_has(e, MaskBackdrop) ? ui_text_backdrop : 0);
}
zox_tag(RenderAtCamera);    // drawn round each camera that renders it, its position the camera's (the skybox)
// Events
zox_tag(ShadersCompiled);
zox_tag(ShadersReady);
zox_tag(ShaderRequest);
zox_tag(MaterialRequest);
zox_tag(ShaderReady);
zox_tag(MaterialReady);
zox_tag(RenderingRestored);
zox_tag(DisableDepthTest);
zox_tag(MeshClearCache);
zox_tag(BuildMeshColors);
zox_tag(MeshColorsDirty);
zox_tag(RenderTextureDirty);
// Properties
zox_tag(MeshBuilt);
zox_tag(MeshColorsBuilt);
// Links
zox_tag(PreparingMesh);
zox_tag(ActiveMesh);
// Properties
zoxc_int2(TextureSize);
zoxc_float(Brightness);
zoxc_float(BlockBrightness);    // blocks' light on it (glow stones, lamps), 0 to 1: Brightness is the sky's (doc/features/day_night.md)
zoxc_float(Alpha);
// a mesh or instance appearing or leaving, dithered (doc/design/blocks.md): its hidden part, 0 drawn whole, 1 hidden;
//  MeshFading while it changes (mesh_fade_system), MeshFadeOut leaving (the other pixels dropped: a lod swap's two
//  meshes cross fade, no holes)
zoxc_float(MeshFade);
zox_tag(MeshFading);
zox_tag(MeshFadeOut);
zoxc_byte(RenderOrder);
zoxc_byte(RenderDepth);
zoxc_byte(MaxRenderDepth);
zoxc_byte(RenderDistance);
// Links
zox_tag(MaterialLink);
zox_tag(ShaderLink);
zox_tag(ShaderVertexLink);
zox_tag(ShaderFragmentLink); // links to a shader entity
zox_tag(InstanceLink);     // links an instance renderer to the lod mesh it draws
zox_tag(MeshLink);         // the mesh something is drawn as (a particle): one mesh's share tables, an instanced draw a table
zox_tag(RendererLink);     // links to a child renderer, i.e. a characters instance renderer
// Models
zox_tag(ModelLink);          // links to a model, or a model group
#define model_lods_max_length 8
// a model's lod meshes by depth, as a spawn function returns them (its children are deferred in a system, not found
//  yet); a model's meshes are its children, found by get_model_lod_mesh, no component
typedef struct {
    entity value[model_lods_max_length];
} ModelLods;
// Render Data
zoxc_uint(MeshRenderCount);
zoxc_arrayd(MeshIndicies, int);
zoxc_arrayd(MeshVertices, float3);
zoxc_arrayd(MeshVertices2D, float2);
zoxc_arrayd(MeshUVs, float2);
zoxc_arrayd(MeshColors, color);     // a vertex's colour, its alpha its glow (0 none, doc/plans/hdr.md), not see through
// GPU Links
#include "material_gpu_link.c"
#include "texture_gpu_link.c"
#include "ubo_gpu_link.c"
#include "mesh_gpu_link.c"
#include "uvs_gpu_link.c"
#include "colors_gpu_link.c"
#include "shader_gpu_link.c"
#include "gpu_mesh.c"
// Events
zox_tag(BuildMesh);
zox_tag(BuildMeshWeights);
zox_tag(MeshDirty);
zox_tag(SkeletonMeshDirty);
zox_tag(UpdateInstanceLod);     // a renderer instance at a new RenderDepth: its lod mesh to link (sys/lod_instance_system.c)

static inline int2 get_texture_size(ecs* world, entity e) {
    return zox_getv(e, TextureSize);
}

// its settings, each its own tag (a setting's observer finds it by it, not its name)
zox_tag(SettingFog);
zox_tag(SettingDownscale);
zox_tag(SettingFaceView);
zox_tag(SettingFades);
zox_tag(SettingFaceGrid);

void zox_components_rendering(ecs *world) {
    zoxd_tag(SettingFog);
    zoxd_tag(SettingDownscale);
    zoxd_tag(SettingFaceView);
    zoxd_tag(SettingFades);
    zoxd_tag(SettingFaceGrid);

    zoxd_tag(Mesh);
    zoxd_tag(RenderTexture);
    zoxd_tag(RenderParallel);
    zoxd_tag(Shader);
    zoxd_tag(Material);
    zoxd_tag(SingleMaterial);
    zoxd_tag(RendererInstance);
    zoxd_tag(VoxMesh);
    zoxd_tag(ChunkMesh);
    zoxd_tag(TransparentMesh);
    zoxd_tag(TransparentMaterial);
    zoxd_tag(RenderAtCamera);
    zoxd_nf_link(MeshTextureLink);
    zoxd_color(FillColor);
    zoxd_color(OutlineColor);
    zoxd_tag(TextureMask);
    zoxd_tag(MaskBackdrop);
    // Properties
    zoxd_tag(DisableDepthTest);
    zoxd_nf_tag(ShadersCompiled);
    zoxd_nf_tag(ShadersReady);
    zoxd_nf_tag(ShaderRequest);
    zoxd_nf_tag(MaterialRequest);
    zoxd_nf_tag(ShaderReady);
    zoxd_nf_tag(MaterialReady);
    zoxd_nf_tag(RenderingRestored);
    zoxd_tag(MeshClearCache);
    // Links
    zoxd_nf_link(PreparingMesh);
    zoxd_nf_link(ActiveMesh);
    // zoxd_nf_tag
    // Events
    zoxd_tag_event(BuildMesh);
    zoxd_tag_event(BuildMeshColors);
    zoxd_tag_event(BuildMeshWeights);
    zoxd_tag_event(MeshColorsDirty);
    zoxd_tag_event(RenderTextureDirty);
    zoxd_tag_event(MeshDirty);
    zoxd_tag_event(SkeletonMeshDirty);
    zoxd_tag_event(UpdateInstanceLod);
    // Properties (Not used in system queries)
    zoxd_nf_tag(MeshBuilt);
    zoxd_nf_tag(MeshColorsBuilt);
    // data
    zoxd_byte(RenderOrder);
    // Properties
    zoxd_int2(TextureSize);
    zoxd_byte(RenderDepth);
    zoxd_byte(MaxRenderDepth);
    zoxd_byte(RenderDistance);
    zoxd_float(Brightness);
    zoxd_float(BlockBrightness);
    zoxd_float(Alpha);
    zoxd_float(MeshFade);
    zoxd_tag(MeshFading);
    zoxd_tag(MeshFadeOut);
    // Links
    zoxd_nf_link(MaterialLink);
    zoxd_nf_link(InstanceLink);
    zoxd_tag(MeshLink);
    zox_add_id(zox_id(MeshLink), EcsExclusive);     // one mesh each; it fragments, unlike a zoxd_nf_link
    zoxd_nf_link(RendererLink);
    zoxd_nf_link(ShaderLink);
    zoxd_nf_link(ShaderVertexLink);
    zoxd_nf_link(ShaderFragmentLink);
    zoxd_nf_link(ModelLink);
    // Render Data
    zoxd_uint(MeshRenderCount);
    zoxd_arrayd(MeshIndicies);
    zoxd_arrayd(MeshVertices);
    zoxd_arrayd(MeshVertices2D);
    zoxd_arrayd(MeshUVs);
    zoxd_arrayd(MeshColors);
    // GPU Links
    zoxd_guint_dest(MaterialGPULink);
    zoxd_guint_dest(TextureGPULink);
    zoxd_guint2_dest(MeshGPULink);
    zoxd_guint_dest(UvsGPULink);
    zoxd_guint_dest(ColorsGPULink);
    zoxd_guint_dest(UboGPULink);
    zoxd_guint_dest(ShaderGPULink);
    // gpu meshes
    zoxd_tag(GpuMesh);
    zoxd_guint2_dest(MeshCommandGPULink);
    zoxd_uint(MeshFaceRoom);
    zoxd_dest(MeshFence);
    zoxd_arrayd(GridVoxels);
    zoxd_arrayd(GridLights);
    zoxd_arrayd(GridBorderSamples);
    zoxd_uint(GridPresent);
    zoxd_uint(GridLightsPresent);
    zoxd_tag(GridFilled);
    zoxd_uint(GridFaces);
    zoxd_guint_dest(ComputeGPULink);
    zoxd_guint2_dest(GridGPULink);
    zoxd_guint_dest(TilemapUVsGPULink);
    zoxd_guint_dest(VaoGPULink);
}
