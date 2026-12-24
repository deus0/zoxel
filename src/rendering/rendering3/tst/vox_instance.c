// tst: vox_instance_render, a visible instance renderer is drawn by vox_instance_render_system
//  - its own quad, instance and camera (no game): an app test in rendering's own build
zox_tst_draws zox_tst_vox_instance_draws;


void zox_tst_vox_instance_check(ecs* world) {
    zox_tst_draws* draws = &zox_tst_vox_instance_draws;
    entity e = draws->candidate;
    entity mesh = zox_get_link(world, e, InstanceLink);
    const uint drawn = zox_drawn_vox_instances - draws->baseline;
    zox_log("[tst] vox instance [%s] mesh [%s], drawn [%u] instances within [%i] frames",
        zox_getn(e), zox_getn(mesh), drawn, zox_tst_draws_window);
    zox_tst_check(drawn, "no vox instances drawn within [%i] frames", zox_tst_draws_window);
    if (drawn) {
        return;
    }
    // same skips as vox_instance_render_system
    zox_tst_check(zox_valid(material_vox_instance), "material_vox_instance invalid");
    if (zox_valid(material_vox_instance)) {
        zox_tst_check(zox_getv(material_vox_instance, MaterialGPULink),
            "material_vox_instance has no MaterialGPULink");
        zox_tst_check(zox_getv(material_vox_instance, UboGPULink),
            "material_vox_instance has no UboGPULink");
    }
    zox_tst_check(zox_valid(mesh), "[%s] InstanceLink invalid", zox_getn(e));
    if (zox_valid(mesh)) {
        zox_tst_check(zox_has(mesh, MeshIndicies), "instance mesh [%s] has no MeshIndicies", zox_getn(mesh));
        if (zox_has(mesh, MeshIndicies)) {
            const MeshIndicies* indicies = zox_get(mesh, MeshIndicies);
            zox_tst_check(indicies->length, "instance mesh [%s] has 0 indicies", zox_getn(mesh));
        }
        zox_tst_check(zox_has(mesh, MeshGPULink), "instance mesh [%s] has no MeshGPULink", zox_getn(mesh));
        if (zox_has(mesh, MeshGPULink)) {
            const guint2 gpu = zox_getv(mesh, MeshGPULink);
            zox_tst_check(gpu.x && gpu.y, "instance mesh [%s] MeshGPULink [%u:%u]", zox_getn(mesh), gpu.x, gpu.y);
        }
        zox_tst_check(zox_has(mesh, ColorsGPULink) && zox_getv(mesh, ColorsGPULink),
            "instance mesh [%s] has no ColorsGPULink", zox_getn(mesh));
    }
    zox_tst_check_camera_filter(world, e);
}

// the fixture: a coloured quad's mesh, one instance of it at the origin and a camera 4 back looking at it (cameras
//  look down -z), no game; spawned once rendering and the instance material are ready
entity zox_tst_vox_instance_mesh = 0, zox_tst_vox_instance_camera = 0;

static void zox_tst_vox_instance_spawn(ecs* world) {
    const entity mesh = zox_new();
    zox_setv(mesh, MeshGPULink, spawn_gpu_mesh_buffers());
    zox_setv(mesh, ColorsGPULink, zox_gpu_create_buffer());
    MeshIndicies indicies = { 0 };
    MeshVertices vertices = { 0 };
    MeshColors colors = { 0 };
    initialize_MeshIndicies(&indicies, 6);
    initialize_MeshVertices(&vertices, 4);
    initialize_MeshColors(&colors, 4);
    const int quad[6] = { 0, 1, 2, 2, 1, 3 };
    memcpy(indicies.value, quad, sizeof(quad));
    for (int i = 0; i < 4; i++) {
        vertices.value[i] = (float3) { (float) (i % 2) - 0.5f, (float) (i / 2) - 0.5f, 0 };
        colors.value[i] = (color) { 200, 100, 50, 255 };
    }
    zox_set_ptr(mesh, MeshIndicies, indicies);
    zox_set_ptr(mesh, MeshVertices, vertices);
    zox_set_ptr(mesh, MeshColors, colors);
    zox_setv(mesh, MeshRenderCount, 0);
    zox_add(mesh, MeshDirty);
    zox_tst_vox_instance_mesh = mesh;
    const entity instance = zox_ins(world, prefab_renderer_instance);
    zox_link(world, instance, InstanceLink, mesh);
    zox_tst_vox_instance_draws.candidate = instance;
    zox_tst_vox_instance_camera = spawn_viewport_camera(world, main_app, (float3) { 0, 0, 4 }, quaternion_identity, 60,
        single_screen_to_canvas);
}

byte zox_tst_vox_instance_ready(ecs* world) {
    if (!zox_tst_vox_instance_mesh) {
        zox_tst_waiting = "rendering and the vox instance material";
        if (!rendering || !zox_valid(main_app) || !zox_has(main_app, ShadersReady) || !zox_valid(material_vox_instance) ||
            !zox_getv(material_vox_instance, MaterialGPULink))
        {
            return 0;
        }
        zox_tst_vox_instance_spawn(world);
        return 0;
    }
    return zox_tst_draws_ready(world, &zox_tst_vox_instance_draws, zox_drawn_vox_instances,
        "its instance drawn");
}

void zox_tsts_vox_instance_render(ecs* world) {
    (void) world;
    zox_tst_add("vox_instance_render", zox_tst_vox_instance_ready, zox_tst_vox_instance_check, 30);
    zox_tst_set_args("vox_instance_render", "--window 128x128");
    zox_tst_set_setup("vox_instance_render", zox_tst_renderer_setup_or(NULL), 1);
    zox_tst_set_app("vox_instance_render");
}
