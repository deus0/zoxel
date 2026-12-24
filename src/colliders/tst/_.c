#include "grid2.c"
#include "grid3.c"
#include "capsule_maths.c"
#include "edge.c"
#include "triangle_contains.c"
#include "perf_spheres.c"

void zox_tsts_colliders(void) {
    zox_tst_add("collider_edge", zox_tst_collider_edge_ready, zox_tst_collider_edge_check, 10);
    zox_tst_set_setup("collider_edge", NULL, 1);
    zox_tst_add("triangle_contains", zox_tst_triangle_contains_ready, zox_tst_triangle_contains_check, 10);
    zox_tst_set_setup("triangle_contains", NULL, 1);
    zox_tsts_grid2();
    zox_tsts_grid3();
    zox_tsts_capsule_maths();
    zox_tsts_perf_spheres();
}
