// A viewport-space backdrop for the world render pass.
zox_tag(Skybox2);
zox_tag(SkyDaylight);
static entity prefab_skybox2;
static entity shader_skybox2;

entity spawn_skybox2(ecs* world, entity owner, byte daylight) {
    zox_instance(prefab_skybox2);
    zox_set_parent(world, e, owner);
    if (daylight) {
        zox_add(e, SkyDaylight);
    }
    if (shader_skybox2) {
        zox_link(world, e, ShaderLink, shader_skybox2);
        zox_add(e, MaterialRequest);
    }
    return e;
}

#include "sys/render.c"

void import_sky2(ecs* world) {
    zox_module(sky2);
    zoxd_tag(Skybox2);
    zoxd_tag(SkyDaylight);
    zox_prefab();
    zox_prefab_name("skybox2");
    add_sky_components(world, e);
    zox_add(e, Skybox2);
    zox_setv(e, MaterialGPULink, 0);
    prefab_skybox2 = e;
    shader_skybox2 = spawn_shader_request(world, "shader_skybox2", "skybox2.vert", "skybox2.frag");
    zox_render3_system(0, skybox2_render_system,
        [in] rendering.MaterialGPULink,
        [none] sky2.Skybox2,
        [none] !core.Invisible,
        [none] !sky.SkyColorsDirty);
}
