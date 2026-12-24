typedef struct {
    gint vertex_position;
    gint vertex_color;
    gint bone_index;
    gint mvp_matrix;
    gint bone_rows;
    gint brightness;
    gint block_brightness;  // blocks' light on its character (BlockBrightness), brightness the sky's
    gint paint_weights;
    gint outline;           // its outline id in the mask (doc/features/outlines.md)
    gint fade;              // its character's (MeshFade: streamed in or out)
    gint alpha;             // bonet.frag's: a see through body's (a ghost's material Alpha), the debug view's bonet_debug_alpha
    gint split_plane;       // a half of it cut (MeshSplit)
} MaterialBone;
#define bonet_debug_alpha 0.35f
zoxc_custom(MaterialBone);

MaterialBone create_MaterialBone(guint material) {
    return (MaterialBone) {
        zox_gpu_get_material_attribute(material, "vertex_position"),
        zox_gpu_get_material_attribute(material, "vertex_color"),
        zox_gpu_get_material_attribute(material, "bone_index"),
        zox_gpu_get_material_property(material, "mvp_matrix"),
        zox_gpu_get_material_property(material, "bone_rows"),
        zox_gpu_get_material_property(material, "brightness"),
        zox_gpu_get_material_property(material, "block_brightness"),
        zox_gpu_get_material_property(material, "paint_weights"),
        zox_gpu_get_material_property(material, "outline"),
        zox_gpu_get_material_property(material, "fade"),
        zox_gpu_get_material_property(material, "alpha"),
        zox_gpu_get_material_property(material, "split_plane")
    };
}

entity spawn_material_bone(ecs *world, byte transparent) {
    const char* name = transparent ? "material_bonet" : "material_bone";
    const char* fragment = transparent ? "bonet.frag" : "bone.frag";
    const entity e = spawn_material_request(world, name, "bone.vert", fragment);
    if (e) {
        zox_add(e, MaterialBone);
    }
    return e;
}

static void material_bone_ready_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const MaterialBone data = create_MaterialBone(zox_getv(e, MaterialGPULink));
        zox_set_data(e, MaterialBone, data);
    }
}
