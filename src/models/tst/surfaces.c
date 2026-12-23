// tst: furniture_surfaces, a surface node (sys/surface.c) on a row of boxes, one a material and a last left plain
//  - beside the same boxes with no surfaces: the same voxels solid, each its box's colour or a shade of it
//  - each material shows 2 shades or more, the last box its one colour; every voxel within its palette
//  - the same seed the same voxels, another's not
//  - run: bash bsh/tst.sh furniture_surfaces
entity zox_tst_surface_graphs[2];   // plain, surfaced
entity zox_tst_surface_voxes[4];    // plain, surfaced, its seed again, another seed

static entity zox_tst_surface_graph(ecs* world, byte surfaced) {
    const entity graph = spawn_model_graph(world, 0, "tst surfaces", 0);
    entity last = graph;
    for (byte i = 0; i <= surface_end; i++) {
        block_graph_tint(world, &last, 1 - 0.05f * i);
    }
    for (byte i = 0; i <= surface_end; i++) {
        block_graph_box(world, &last, 1, (byte3) { 2 * i, 0, i }, (byte3) { 4, 6 + i, 9 }, i + 1);    // each over the one before
    }
    for (byte i = 0; surfaced && i < surface_end; i++) {
        block_graph_surface(world, &last, i + 1, i);
    }
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}

byte zox_tst_furniture_surfaces_ready(ecs* world) {
    if (!zox_tst_surface_voxes[0]) {
        for (byte i = 0; i < 2; i++) {
            zox_tst_surface_graphs[i] = zox_tst_surface_graph(world, i);
        }
        for (byte i = 0; i < 4; i++) {
            const zox_tst_block_vox_case c = { .graph = &zox_tst_surface_graphs[i > 0], .fill = { 140, 90, 50, 255 }, .depth = 5 };
            zox_tst_surface_voxes[i] = zox_tst_block_vox_spawn(world, &c, i == 3 ? 778 : 777);
        }
        return 0;
    }
    zox_tst_waiting = "the boxes to generate";
    for (byte i = 0; i < 4; i++) {
        if (zox_has(zox_tst_surface_voxes[i], Generating)) {
            return 0;
        }
    }
    return 1;
}

void zox_tst_furniture_surfaces_check(ecs* world) {
    const entity plain = zox_tst_surface_voxes[0], surfaced = zox_tst_surface_voxes[1];
    const byte depth = zox_getv(plain, NodeDepth), length = octree_size(depth), swatches = surface_end + 1;
    byte used[256] = { 0 };
    int moved = 0, strays = 0;
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        const byte before = getv_VoxelNode(zox_get(plain, VoxelNode), depth, (byte3) { x, y, z });
        const byte after = getv_VoxelNode(zox_get(surfaced, VoxelNode), depth, (byte3) { x, y, z });
        moved += !before != !after;
        // each surface node adds its colour's shades after the ones before it
        strays += before && after != before && (after <= swatches || (after - swatches - 1) / (surface_shades - 1) != before - 1);
        used[after] = 1;
    }
    zox_tst_check(!moved, "[%i] voxels came or went with the surfaces", moved);
    zox_tst_check(!strays, "[%i] voxels aren't a shade of their own box's colour", strays);
    for (byte i = 0; i < surface_end; i++) {
        int shades = used[i + 1];
        for (byte j = 0; j < surface_shades - 1; j++) {
            shades += used[swatches + 1 + i * (surface_shades - 1) + j];
        }
        zox_log("[tst] [metric] furniture_surfaces surface [%i] shows [%i] shades", i, shades);
        zox_tst_check(shades >= 2, "surface [%i] shows [%i] shades: flat", i, shades);
    }
    const int unpainted = zox_tst_block_vox_unpainted(world, surfaced);
    zox_tst_check(!unpainted, "[%i] voxels past the palette", unpainted);
    int solid;
    const int again = zox_tst_block_vox_diff(world, surfaced, zox_tst_surface_voxes[2], &solid);
    const int other = zox_tst_block_vox_diff(world, surfaced, zox_tst_surface_voxes[3], &solid);
    zox_log("[tst] [metric] furniture_surfaces [%i] solid, [%i] differ from its seed's, [%i] from another's", solid, again, other);
    zox_tst_check(solid > 0 && !again, "[%i] of [%i] voxels differ from another of the same seed", again, solid);
    zox_tst_check(other > 0, "another seed's grain is the same");
}
