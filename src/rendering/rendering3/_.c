byte transparent_meshes = 0;
byte paint_weights = 0;     // skeleton meshes coloured by their bones (bone.vert), the Paint Weights setting, tst body_weights
byte zox_grass_animation = 1;           // setting: "Grass Animation"
float zox_grass_sway_strength = 0.07f;  // world units the grass tips move
// draw counters, only ever increase, read by tests (rendering3/tst)
uint zox_drawn_skeleton_meshes = 0;
uint zox_drawn_vox_instances = 0;
uint zox_drawn_chunks = 0;
uint zox_drawn_elements3 = 0;
double zox_vox_instance_render_ms = 0;    // vox_instance_render_system's time, summed (tst vox_instances_stress)
entity material_bone;
entity material_bonet;
entity shader_basic3;
entity shader_textured3_overlay;
entity material_basic3D;

#include "dat/_.c"
#include "mat/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

static void gpu_dispose_rendering3_event(iter* it) {
    zox_sys_world();
    gpu_dispose_rendering3(world);
}

static void gpu_restore_rendering3_event(iter* it) {
    zox_sys_world();
    gpu_restore_rendering3(world);
}

void import_rendering3(ecs* world) {
    zox_on_add(gpu_dispose_rendering3_event, [none] apps.GpuDispose);
    zox_on_add(gpu_restore_rendering3_event, [none] rendering.RenderingRestored);
    zox_module(rendering3);
    zox_gpu_share_block("InstanceMatrices", zox_instance_matrices_binding);
    zox_components_rendering3(world);
    zox_systems_basics3(world);
    zox_on_add(material_basic3D_ready_event, [none] rendering.MaterialReady, [none] rendering3.MaterialBasic3D);
    zox_on_add(material_colored3D_ready_event, [none] rendering.MaterialReady, [none] rendering3.MaterialColored3D);
    zox_on_add(material_colored3D_lit_ready_event, [none] rendering.MaterialReady, [none] rendering3.MaterialColoredLit3D);
    zox_on_add(material_colored3D_faces_ready_event, [none] rendering.MaterialReady, [none] rendering3.MaterialColoredFaces3D);
    zox_on_add(material_element3_ready_event, [none] rendering.MaterialReady, [none] rendering3.MaterialTextured3D);
    zox_on_add(material_bone_ready_event, [none] rendering.MaterialReady, [none] rendering3.MaterialBone);
#ifndef zox_disable_rendering_instances
    zox_on_add(material_vox_instance_ready_event, [none] rendering.MaterialReady, [none] rendering3.MaterialVoxInstance);
    zox_on_add(material_vox_instance_sway_ready_event, [none] rendering.MaterialReady, [none] rendering3.MaterialVoxInstanceSway);
#endif
    zox_shaders_rendering3(world);
#ifdef zox_tests
    zox_tsts_rendering3(world);
#endif
    zox_prefabs_rendering3(world);
    zox_events_rendering3(world);
}

