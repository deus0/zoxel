#include "updates.c"

// the 2D square mesh, plain gl buffers: let go of and made again with the gpu
void gpu_dispose_rendering2(ecs* world) {
    (void) world;
    dispose_square_mesh();
}

// and the 2D materials' uniform locations looked up again
void gpu_restore_rendering2(ecs* world) {
    initialize_square_mesh_textured();
    zox_gpu_relocate(attributes_matrixui);
    zox_gpu_relocate(MaterialTextured2D);
    zox_each_begin(MaterialBlur);
        const MaterialGPULink* material = zox_get(e, MaterialGPULink);
        MaterialVignette* vignette = zox_get_mut(e, MaterialVignette);
        MaterialTint* tint = zox_get_mut(e, MaterialTint);
        MaterialLids* lids = zox_get_mut(e, MaterialLids);
        if (!material || !material->value || !vignette || !tint || !lids) continue;
        zox_each_o(MaterialBlur, blur);
        blur->value = zox_gpu_get_material_property(material->value, "blur");
        vignette->value = zox_gpu_get_material_property(material->value, "vignette");
        tint->value = zox_gpu_get_material_property(material->value, "tint");
        lids->value = zox_gpu_get_material_property(material->value, "lids");
    zox_each_end();
}

static void material_textured2D_ready_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const guint material = zox_getv(e, MaterialGPULink);
        const MaterialTextured2D data = create_MaterialTextured2D(material);
        zox_set_data(e, MaterialTextured2D, data);
        initialize_square_mesh_textured();
    }
}
