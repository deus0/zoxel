#include "split.c"
#include "bind_mesh.c"
#include "clones.c"
#include "layered.c"
#include "element3.c"
#include "gpu.c"
#include "outlines.c"

void catch_basic3D_errors(char* function_name) {
#ifdef is_catch_basic3D_errors
    check_opengl_error(function_name);
#else
    (void) function_name;
#endif
}

void zox_shaders_rendering3(ecs *world) {
    spawn_material_basic3(world);
    spawn_material_colored3(world);
    spawn_material_colored3_lit(world);
    spawn_material_colored3_faces(world);
    shader_textured3D = spawn_shader_request(world, "shader_textured3", "textured3D.vert", "textured3D.frag");
    shader_textured3_overlay = spawn_shader_request(world, "shader_textured3_overlay", "textured3D.vert", "textured3_overlay.frag");
    spawn_material_element3(world);
#ifndef zox_disable_rendering_instances
    spawn_material_vox_instance(world);
    spawn_material_vox_instance_sway(world);
#endif
    material_bone = spawn_material_bone(world, 0);
    material_bonet = spawn_material_bone(world, 1);
}
