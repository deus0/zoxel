// tst: collider_grid2, a box swept through cells in quadtrees made by hand, no chunks or terrain
//  - two trees of 4 cells a side beside each other, left and right of 0: a floor of rock along the bottom row, a wall
//    in the right one; past them there's no tree, so nothing stops it
//  - run: bash bsh/tst.sh collider_grid2
typedef struct { void* ptr; byte value; } zox_tst_grid2_node;

static byte zox_tst_grid2_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_grid2_check(ecs* world) {
    (void) world;
    enum { rock = 7, water = 3 };
    const byte left[] = { rock, rock, rock, rock,  0, 0, 0, 0,  0, 0, 0, 0,  0, 0, 0, 0 };
    const byte right[] = { rock, rock, rock, rock,  water, 0, rock, 0,  0, 0, rock, 0,  0, 0, 0, 0 };
    zox_tst_grid2_node roots[2] = { 0 };
    quadtree_from_array(&roots[0], sizeof(roots[0]), 2, left);
    quadtree_from_array(&roots[1], sizeof(roots[1]), 2, right);
    const collider_tree2 trees[] = { { &roots[0], { -1, 0 } }, { &roots[1], { 0, 0 } } };
    collider_grid2 grid = { .trees = trees, .count = 2, .scale = 0.5f, .depth = 2, .stride = sizeof(roots[0]) };
    grid.solid[rock] = 1;
    const float2 half = { 0.2f, 0.25f };
    byte2 hit;
    // across both trees' side to the wall at x 1, through water, over the floor's top at y 0.5
    float2 to = collider_grid2_sweep(&grid, (float2) { -1.5f, 0.75f }, (float2) { 9, 0.75f }, half, &hit);
    zox_tst_check(hit.x && !hit.y && float_abs(to.x - 0.8f) < 0.0001f && to.y == 0.75f, "it got to [%f %f], hit [%i %i]",
        to.x, to.y, hit.x, hit.y);
    zox_tst_check(collider_grid2_stands(&grid, to, half), "nothing under its feet on the floor");
    // down past the floor in one go
    to = collider_grid2_sweep(&grid, (float2) { -0.75f, 1.5f }, (float2) { -0.75f, -40 }, half, &hit);
    zox_tst_check(!hit.x && hit.y && float_abs(to.y - 0.75f) < 0.0001f, "it fell to [%f], hit [%i %i]", to.y, hit.x, hit.y);
    // past the trees
    to = collider_grid2_sweep(&grid, (float2) { -3, 1.5f }, (float2) { -3, -40 }, half, &hit);
    zox_tst_check(!hit.y && to.y == -40 && !collider_grid2_stands(&grid, (float2) { -3, 0.75f }, half), "no tree there stopped it at [%f]", to.y);
    quadtree_collapse(&roots[0], sizeof(roots[0]));
    quadtree_collapse(&roots[1], sizeof(roots[1]));
}

static void zox_tsts_grid2(void) {
    zox_tst_add("collider_grid2", zox_tst_grid2_ready, zox_tst_grid2_check, 30);
    zox_tst_set_setup("collider_grid2", NULL, 1);
}
