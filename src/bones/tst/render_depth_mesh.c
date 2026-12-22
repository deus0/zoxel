// tst: render_depth_mesh, setting a RenderDepth alone (no dirty state) gets a character and an instance its lod's mesh
//  - a bare skeleton on an owner with a small vox: a mesh prepared at the owner's depth, another once it's set again,
//    none while it stays the same
//  - an instance of a model with a mesh at two depths: linked to its depth's, then to the other's once it's set
//  - run: bash bsh/tst.sh render_depth_mesh
static byte zox_tst_render_depth_mesh_ready(ecs* world) {
    (void) world;
    return 1;
}

static byte zox_tst_rdm_prepared(ecs* world, entity skeleton) {
    zox_run(world, zox_id(skeleton_meshes_system));
    const entity mesh = zox_get_link(world, skeleton, PreparingMesh);
    return zox_valid(mesh) ? zox_getv(mesh, RenderDepth) : 255;
}

static void zox_tst_render_depth_mesh_check(ecs* world) {
    const entity owner = zox_new();
    const entity vox = zox_new();
    const entity skeleton = spawn_skeleton(world, owner);
    zox_setv(vox, NodeDepth, 4);
    ColorRGBs colors = { 0 };
    resize_ColorRGBs(&colors, 1);
    colors.value[0] = color_rgb_white;
    zox_set_ptr(vox, ColorRGBs, colors);  // copied in
    dispose_ColorRGBs(&colors);
    zox_set_link(world, owner, VoxLink, vox);
    zox_setv(owner, RenderDepth, 3);
    const byte first = zox_tst_rdm_prepared(world, skeleton);
    const entity mesh = zox_get_link(world, skeleton, PreparingMesh);
    const byte same = zox_tst_rdm_prepared(world, skeleton) == first &&
        zox_get_link(world, skeleton, PreparingMesh) == mesh;
    zox_setv(owner, RenderDepth, 2);
    const byte second = zox_tst_rdm_prepared(world, skeleton);
    zox_tst_check(first == 3, "the skeleton prepared a mesh at depth [%i], not its owner's [3]", first);
    zox_tst_check(same, "the skeleton prepared another mesh, its owner's depth the same");
    zox_tst_check(second == 2, "the skeleton prepared a mesh at depth [%i], its owner's set to [2]", second);

    const entity model = zox_new();
    entity meshes[2];
    for (byte i = 0; i < 2; i++) {
        meshes[i] = zox_new();
        zox_add(meshes[i], Mesh);
        zox_setv(meshes[i], RenderDepth, i);
        zox_set_parent(world, meshes[i], model);
    }
    const entity instance = zox_new();
    zox_add(instance, RendererInstance);
    zox_set_link(world, instance, ModelLink, model);
    for (byte i = 0; i < 2; i++) {
        zox_setv(instance, RenderDepth, i);
        zox_run(world, zox_id(lod_instance_system));
        zox_tst_check(zox_get_link(world, instance, InstanceLink) == meshes[i],
            "the instance isn't linked to its model's mesh at depth [%i]", i);
        zox_tst_check(!zox_has(instance, UpdateInstanceLod), "the instance's lod is still work to do");
    }
    zox_delete(instance);
    zox_delete(model);
    zox_delete(owner);
    zox_delete(vox);
}

void zox_tsts_render_depth_mesh(ecs* world) {
    zox_tst_add("render_depth_mesh", zox_tst_render_depth_mesh_ready, zox_tst_render_depth_mesh_check, 30);
    zox_tst_set_setup("render_depth_mesh", NULL, 1);
}
