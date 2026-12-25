// tst: collider_grid3, a box against cells in octrees made by hand, no chunks or terrain
//  - two trees of 4 cells a side beside each other, left and right of x 0, their bottom layer rock; the right one, coarser
//    (2 a side), has a wall of rock at x 1 and a door on the cell before it: solid until it's on in the second tree
//  - contacts and sweeps over their seam, a tree that's missing, a cell past the trees it holds
//  - run: bash bsh/tst.sh collider_grid3
typedef struct { void* ptr; byte value; } zox_tst_grid3_node;

static byte zox_tst_grid3_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_grid3_check(ecs* world) {
    (void) world;
    enum { rock = 7, water = 3, door = 9 };
    const size_t stride = sizeof(zox_tst_grid3_node);
    zox_tst_grid3_node roots[2] = { 0 }, on = { 0 };
    for (byte x = 0; x < 4; x++) for (byte z = 0; z < 4; z++) {
        set_octree_value(&roots[0], 2, (byte3) { x, 0, z }, rock, 0, stride, 0);
    }
    for (byte z = 0; z < 2; z++) {
        set_octree_value(&roots[1], 1, (byte3) { 0, 0, z }, z ? rock : door, 0, stride, 0);
        set_octree_value(&roots[1], 1, (byte3) { 1, 0, z }, rock, 0, stride, 0);
        set_octree_value(&roots[1], 1, (byte3) { 1, 1, z }, rock, 0, stride, 0);
        set_octree_value(&roots[1], 1, (byte3) { 0, 1, z }, water, 0, stride, 0);
    }
    byte cells[256] = { 0 };
    cells[rock] = collider_cell_solid;
    cells[door] = collider_cell_solid | collider_cell_open;
    collider_tree3 trees[2] = { { &roots[0], NULL, 2 }, { &roots[1], NULL, 1 } };
    collider_grid3 grid = { .cells = cells, .scale = 0.5f, .depth = 2, .stride = stride, .active_stride = stride };
    const int held = collider_grid3_hold(&grid, (int3) { -3, 1, 1 }, (int3) { 2, 2, 2 }, 1);
    grid.trees = trees;
    zox_tst_check(held == 2 && grid.from.x == -1 && grid.size.x == 2, "it holds [%i] trees from [%i]", held, grid.from.x);
    const float3 half = { 0.2f, 0.25f, 0.2f };
    // onto the left floor (its top y 0.5), over the seam, to the right tree's step (its cells a metre, its top y 1)
    float distance = -9;
    byte hit = collider_grid3_sweep_axis(&grid, (float3) { -0.75f, 1.5f, 1.4f }, half, 1, &distance);
    zox_tst_check(hit && float_abs(distance + 0.75f) < 0.0001f, "it fell [%f], hit [%i]", distance, hit);
    distance = 9;
    hit = collider_grid3_sweep_axis(&grid, (float3) { -0.75f, 0.75f, 1.4f }, half, 0, &distance);
    zox_tst_check(hit && float_abs(distance - 0.55f) < 0.0001f, "it went [%f] to the step, hit [%i]", distance, hit);
    // the way out of the floor is up, over the seam of two of its cells too
    float3 normal;
    float depth;
    const obb sunk = obb_aligned((float3) { -0.5f, 0.7f, 1 }, half);
    const byte found = collider_grid3_deepest(&grid, &sunk, NULL, &normal, &depth);
    zox_tst_check(found && normal.y == 1 && float_abs(depth - 0.05f) < 0.0001f, "its way out [%f %f %f] by [%f]",
        normal.x, normal.y, normal.z, depth);
    // the door, shut then on
    const float3 inside = { 0.5f, 0.75f, 0.5f };
    zox_tst_check(collider_grid3_solid_at(&grid, inside), "the shut door isn't solid");
    set_octree_value(&on, 1, (byte3) { 0, 0, 0 }, 1, 0, stride, 0);
    trees[1].actives = &on;
    zox_tst_check(!collider_grid3_overlaps(&grid, obb_aligned(inside, half), inside, collider_cell_solid), "the open door is solid");
    zox_tst_check(!grid.missed, "it was asked for a cell past its trees");
    // a hole opens the cells whose middle is in it, no others
    const obb hole = obb_aligned((float3) { -0.75f, 0.25f, 1.25f }, (float3) { 0.25f, 0.5f, 0.25f });
    grid.hole = &hole;
    zox_tst_check(!collider_grid3_solid(&grid, (int3) { -2, 0, 2 }), "the floor in the hole is solid");
    zox_tst_check(collider_grid3_solid(&grid, (int3) { -3, 0, 2 }) && collider_grid3_solid(&grid, (int3) { -1, 0, 2 }) &&
        collider_grid3_solid(&grid, (int3) { -2, 0, 1 }), "the floor beside the hole is open");
    grid.hole = NULL;
    // a way down onto the left floor, along it over the seam into the step, past everything, and from inside the rock
    float along;
    hit = collider_grid3_ray(&grid, (float3) { -0.9f, 1.3f, 1.2f }, (float3) { -0.7f, 0.1f, 1.4f }, &along, &normal);
    zox_tst_check(hit && normal.y == 1 && float_abs(1.3f - 1.2f * along - 0.5f) < 0.0001f, "its way down met [%f] along, facing [%f]", along, normal.y);
    hit = collider_grid3_ray(&grid, (float3) { -0.9f, 0.7f, 1.2f }, (float3) { 0.6f, 0.8f, 1.3f }, &along, &normal);
    zox_tst_check(hit && normal.x == -1 && float_abs(-0.9f + 1.5f * along) < 0.0001f, "its way along met [%f] along, facing [%f]", along, normal.x);
    zox_tst_check(!collider_grid3_ray(&grid, (float3) { -0.9f, 0.7f, 1.2f }, (float3) { -0.1f, 0.8f, 1.3f }, &along, &normal), "it met something short of the step");
    hit = collider_grid3_ray(&grid, (float3) { -0.9f, 0.2f, 1.2f }, (float3) { -0.9f, 1, 1.2f }, &along, &normal);
    zox_tst_check(hit && along == 0 && normal.y == 0, "it isn't in the rock it starts in");
    zox_tst_check(collider_grid3_solid(&grid, (int3) { -2, 0, 2 }), "the floor is open without a hole");
    // no tree is air, past the ones it holds too, and it says so
    trees[0].root = NULL;
    zox_tst_check(!collider_grid3_solid(&grid, (int3) { -2, 0, 2 }) && !grid.missed, "a missing tree is solid");
    zox_tst_check(!collider_grid3_solid(&grid, (int3) { 9, 0, 2 }) && grid.missed, "a cell past its trees wasn't missed");
    octree_collapse(&roots[0], stride, 0);
    octree_collapse(&roots[1], stride, 0);
    octree_collapse(&on, stride, 0);
}

static void zox_tsts_grid3(void) {
    zox_tst_add("collider_grid3", zox_tst_grid3_ready, zox_tst_grid3_check, 30);
    zox_tst_set_setup("collider_grid3", NULL, 1);
}
