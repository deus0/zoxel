// a palette to its program, the frame after it changed
//  - SkyColorsDirty goes before this reads, not as it reads: a change in the merge that dropped the tag was never sent (a
//    game begun mid blend kept the blend's pink over blue fog, tst sky_colors_lost)
void sky_colors_upload_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(MaterialGPULink);
    zox_sys_in(MaterialSky);
    zox_sys_in(ColorRGB);
    zox_sys_in(SecondaryColorRGB);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(MaterialGPULink, program);
        zox_sys_i(MaterialSky, locations);
        zox_sys_i(ColorRGB, top);
        zox_sys_i(SecondaryColorRGB, bottom);
        if (program->value) {
            zox_gpu_material(program->value);
            zox_gpu_float3(locations->top, color_rgb_to_float3(top->value));
            zox_gpu_float3(locations->bottom, color_rgb_to_float3(bottom->value));
            if (locations->daylight >= 0) {
                zox_gpu_float(locations->daylight, zox_has(e, SkyDaylight));
            }
            zox_disable_material();
        }
    }
    zox_sys_on_end();
} zoxd_system(sky_colors_upload_system);
