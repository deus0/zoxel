// its settings, spawned on the app (App Initialize), applied when one changes (an observer on Dirty)
//  - one toggle, Post Processing, its effects under it (SettingGroupLink: the options menu shows them while it's on)
void app_initialize_post_processing(ecs* world, entity app) {
    const entity post_processing = spawn_setting_byte(world, app, "Post Processing", !zox_disable_post_processing);
    setting_tags(world, post_processing, zox_id(SettingTabVideo), zox_id(SettingPostProcessing));
    apply_post_processing_setting(world, app, !zox_disable_post_processing);    // xr: its eyes' pass on or off
    const entity outlines = spawn_setting_byte(world, app, "Camera Outlines", zox_camera_outlines);
    setting_tags(world, outlines, zox_id(SettingTabVideo), zox_id(SettingCameraOutlines));
    zox_set_link(world, outlines, SettingGroupLink, post_processing);
    // xr: each eye drawn into a target of its own while one's on (xr/fun/eye_target.c)
    if (!zox_gpu_outlines_supported()) {
        zox_add(outlines, SettingUnsupported);
    }
    // doc/plans/hdr.md: 0 clamp, 1 soft, 2 filmic, for a float target's colours past 1
    const entity tonemap = spawn_setting_byte_slider(world, app, "Tonemap", zox_tonemap, (byte2) { 0, 2 });
    setting_tags(world, tonemap, zox_id(SettingTabVideo), zox_id(SettingTonemap));
    zox_set_link(world, tonemap, SettingGroupLink, post_processing);
    if (!zox_gpu_hdr_supported()) {
        zox_add(tonemap, SettingUnsupported);
    }
    const entity bloom = spawn_setting_byte(world, app, "Bloom", zox_bloom);
    setting_tags(world, bloom, zox_id(SettingTabVideo), zox_id(SettingBloom));
    zox_set_link(world, bloom, SettingGroupLink, post_processing);
    if (!zox_gpu_hdr_supported() || !zox_gpu_bloom_supported()) {
        zox_add(bloom, SettingUnsupported);
    }
    const entity noise = spawn_setting_float(world, app, "Noise", zox_noise_strength, (float2) { 0, 1 });
    setting_tags(world, noise, zox_id(SettingTabVideo), zox_id(SettingNoise));
    zox_set_link(world, noise, SettingGroupLink, post_processing);
    // the screen itself in hdr (fun/output.c): vulkan with an hdr screen; off on others shows the same. In xr (no
    //  screen, a headset's images sdr) the eyes' colours kept past white in half floats (zox_xr_hdr)
    const byte hdr_supported = zox_xr_active ? zox_gpu_hdr_supported() : zox_gpu_hdr_output_supported();
    zox_logv("[hdr] output supported [%i]", hdr_supported);
    const entity hdr = spawn_setting_byte(world, app, "HDR", zox_hdr_output_asked != zox_hdr_output_off);
    zox_xr_hdr = zox_xr_active && hdr_supported && zox_hdr_output_asked != zox_hdr_output_off;
    setting_tags(world, hdr, zox_id(SettingTabVideo), zox_id(SettingHdr));
    zox_set_link(world, hdr, SettingGroupLink, post_processing);
    if (!hdr_supported) {
        zox_add(hdr, SettingUnsupported);
        // greyed means off: not asked for, whatever --hdr or the settings file said
        if (zox_hdr_output_asked != zox_hdr_output_canvas && !zox_xr_active) {
            zox_gpu_set_hdr_output(zox_hdr_output_off);
        }
    }
    const entity vignette = spawn_setting_byte(world, app, "Vignette", zox_vignette);
    setting_tags(world, vignette, zox_id(SettingTabVideo), zox_id(SettingVignette));
    zox_set_link(world, vignette, SettingGroupLink, post_processing);
}

void post_processing_settings_on_dirty(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (zox_has(e, SettingNoise)) {
            zox_noise_strength = zox_getv(e, SettingFloat);
            continue;
        }
        if (!zox_has(e, SettingByte)) {
            continue;
        }
        const byte value = zox_getv(e, SettingByte);
        if (zox_has(e, SettingPostProcessing)) {
            apply_post_processing_setting(world, zox_get_parent(world, e), value);
        } else if (zox_has(e, SettingCameraOutlines)) {
            zox_camera_outlines = value;
        } else if (zox_has(e, SettingTonemap)) {
            zox_set_tonemap(world, value);
        } else if (zox_has(e, SettingBloom)) {
            zox_set_bloom(world, value);
        } else if (zox_has(e, SettingVignette)) {
            zox_vignette = value;
        } else if (zox_has(e, SettingHdr) && zox_xr_active) {
            zox_set_post_setting(world, &zox_xr_hdr, value && !zox_has(e, SettingUnsupported));
        } else if (zox_has(e, SettingHdr) && zox_hdr_output_asked != zox_hdr_output_canvas) {
            // unsupported (greyed): kept off, a saved or passed on value ignored
            const byte supported = !zox_has(e, SettingUnsupported);
            zox_gpu_set_hdr_output(value && supported ? zox_hdr_output_hdr10 : zox_hdr_output_off);
        }
    }
}

static void app_initialize_post_processing_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        app_initialize_post_processing(world, it->entities[i]);
    }
}

static void post_processing_viewport_camera_event(iter* it) {
    zox_sys_world();
    const entity camera = ecs_pair_second(world, it->ids[0]);
    if (!zox_valid(camera) || !zox_has(camera, Camera3)) {
        return;
    }
    if (zox_disable_post_processing) {
        camera_set_post_processing(world, camera, 0, 0, 0);
    }
}

void zox_events_post_processing(ecs* world) {
    zox_on_add(app_initialize_post_processing_event, [none] apps.App, [none] core.Initialize);
    zox_on_add(post_processing_viewport_camera_event, [none] (cameras.ViewportCamera, *));
    zox_on_add(
        post_processing_settings_on_dirty,
        [none] settings.Setting,
        [none] core.Dirty,
    );
}
