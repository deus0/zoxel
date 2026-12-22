// Cube sky rendering uses the per-camera RenderView for atmosphere and lighting.
zox_tag(Skybox3);
entity shader_skybox;
static entity prefab_skybox;
entity shader_cloud;
entity prefab_cloud;

#include "pre/shader.c"
#include "pre/cloud.c"
#include "pre/skybox.c"
#include "ins/skybox.c"
#include "sys/spawn.c"
#include "sys/drift.c"

void import_sky3(ecs* world) {
    zox_module(sky3);
    zoxd_tag(Skybox3);
    prefab_cloud = spawn_prefab_cloud(world);
    shader_cloud = spawn_shader_cloud(world);
    zox_system_1(
        clouds_spawn_system,
        zoxp_spawn,
        [in] transforms3.Position3D,
        [none] sounds.SoundListener
    );
    zox_system(
        cloud_drift_system,
        zoxp_physics,
        [out] transforms3.Position3D,
        [none] sky.Cloud
    );
    prefab_skybox = spawn_prefab_skybox(world);
    shader_skybox = spawn_shader_request(world, "shader_skybox", "skybox.vert", "skybox.frag");
}
