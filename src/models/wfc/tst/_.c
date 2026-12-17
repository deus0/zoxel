#include "wfc_node.c"
#include "perf_wfc.c"
#include "wfc2_node.c"
#include "perf_wfc2.c"
#include "wfc.c"
#include "shape_constraints.c"
#include "discovery.c"
#include "hierarchy.c"

static void zox_tsts_wfc(void) {
    zox_tst_add("wfc_hierarchy", zox_tst_perf_wfc_ready, zox_tst_wfc_hierarchy_check, 30);
    zox_tst_set_setup("wfc_hierarchy", NULL, 1);
    zox_tst_add("wfc_discovery", zox_tst_perf_wfc_ready, zox_tst_wfc_discovery_check, 30);
    zox_tst_set_setup("wfc_discovery", NULL, 1);
    zox_tst_add("model_wfc_node", zox_tst_model_wfc_node_ready, zox_tst_model_wfc_node_check, 30);
    zox_tst_set_setup("model_wfc_node", NULL, 1);
    zox_tst_add("model_wfc2_node", zox_tst_model_wfc2_node_ready, zox_tst_model_wfc2_node_check, 30);
    zox_tst_set_setup("model_wfc2_node", NULL, 1);
    zox_tst_add("wfc2_volume", zox_tst_perf_wfc_ready, zox_tst_wfc2_volume_check, 30);
    zox_tst_set_setup("wfc2_volume", NULL, 1);
    zox_tst_add("wfc_shape_constraints", zox_tst_perf_wfc_ready, zox_tst_wfc_shape_constraints_check, 30);
    zox_tst_set_setup("wfc_shape_constraints", NULL, 1);
    zox_tst_add("wfc", zox_tst_wfc_ready, zox_tst_wfc_check, 30);
    zox_tst_add("perf_wfc", zox_tst_perf_wfc_ready, zox_tst_perf_wfc_check, 60);
    zox_tst_set_perf("perf_wfc");
    zox_tst_set_setup("wfc", NULL, 1);
}
