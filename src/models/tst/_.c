#include "model_views.c"
#include "nodes.c"
#include "shape_node.c"
#include "wfc_node.c"
#include "wfc2_node.c"
#include "perf_wfc.c"
#include "perf_wfc2.c"
#include "shapes.c"
#include "gpu_mesh_views.c"
#include "furniture.c"
#include "chest_mask.c"
#include "vox_import.c"
#include "grass_tufts.c"
#include "block_vox_graphs.c"
#include "wfc.c"
#include "gravity_cube_model.c"
#include "vox_see_through.c"
#include "colored_parent.c"
#include "vox_crack.c"
#include "face_view.c"
#include "potion.c"

void zox_tsts_models() {
    zox_tst_add("vox_crack", zox_tst_vox_crack_ready, zox_tst_vox_crack_check, 30);
    zox_tst_add("model_nodes", zox_tst_model_nodes_ready, zox_tst_model_nodes_check, 30);
    zox_tst_add("model_shape_node", zox_tst_model_shape_node_ready, zox_tst_model_shape_node_check, 30);
    zox_tst_set_setup("model_shape_node", NULL, 1);
    zox_tst_add("model_wfc_node", zox_tst_model_wfc_node_ready, zox_tst_model_wfc_node_check, 30);
    zox_tst_set_setup("model_wfc_node", NULL, 1);
    zox_tst_add("model_wfc2_node", zox_tst_model_wfc2_node_ready, zox_tst_model_wfc2_node_check, 30);
    zox_tst_set_setup("model_wfc2_node", NULL, 1);
    zox_tst_add("wfc2_volume", zox_tst_perf_wfc_ready, zox_tst_wfc2_volume_check, 30);
    zox_tst_set_setup("wfc2_volume", NULL, 1);
    zox_tst_add("model_snapshots", zox_tst_model_snapshots_ready, zox_tst_model_snapshots_check, 30);
    zox_tst_set_setup("model_snapshots", NULL, 1);
    zox_tst_add("model_graph_save", zox_tst_model_graph_save_ready, zox_tst_model_graph_save_check, 30);
    zox_tst_set_setup("model_graph_save", NULL, 1);
    zox_tst_set_setup("model_nodes", NULL, 1);
    zox_tst_add("model_views", zox_tst_model_views_ready, zox_tst_model_views_check, 60);
    zox_tst_add("instance_views", zox_tst_instance_views_ready, zox_tst_model_views_check, 60);
    zox_tst_set_setup("model_views", zox_tst_views_setup, 1);
    zox_tst_set_setup("instance_views", zox_tst_views_setup, 1);
    zox_tst_set_app("model_views");
    zox_tst_set_app("instance_views");
    zox_tst_add("furniture_models", zox_tst_furniture_models_ready, zox_tst_furniture_models_check, 60);
    zox_tst_add("chest_mask", zox_tst_chest_mask_ready, zox_tst_chest_mask_check, 30);
    zox_tst_add("potion_level", zox_tst_potion_level_ready, zox_tst_potion_level_check, 30);
    zox_tst_set_setup("potion_level", NULL, 1);
    zox_tst_add("gravity_cube_model", zox_tst_gravity_cube_model_ready, zox_tst_gravity_cube_model_check, 60);
    zox_tst_set_setup("gravity_cube_model", NULL, 1);
    zox_tst_set_setup("furniture_models", NULL, 1);
    zox_tst_add("vox_import", zox_tst_vox_import_ready, zox_tst_vox_import_check, 30);
    zox_tst_set_setup("vox_import", zox_tst_renderer_setup_or(NULL), 1);
    zox_tst_set_app("vox_import");
    zox_tst_add("grass_tufts", zox_tst_grass_tufts_ready, zox_tst_grass_tufts_check, 30);
    zox_tst_add("block_vox_graphs", zox_tst_block_vox_graphs_ready, zox_tst_block_vox_graphs_check, 30);
    zox_tst_add("wfc", zox_tst_wfc_ready, zox_tst_wfc_check, 30);
    zox_tst_add("perf_wfc", zox_tst_perf_wfc_ready, zox_tst_perf_wfc_check, 60);
    zox_tst_set_perf("perf_wfc");
    zox_tst_add("vox_see_through", zox_tst_vox_see_through_ready, zox_tst_vox_see_through_check, 30);
    zox_tst_add("slime_view", zox_tst_slime_view_ready, zox_tst_model_views_check, 60);
    zox_tst_set_setup("slime_view", zox_tst_views_setup, 1);
    zox_tst_set_app("slime_view");
    zox_tst_add("colored_parent", zox_tst_colored_parent_ready, zox_tst_colored_parent_check, 30);
    zox_tst_add("colored_parent_shell", zox_tst_colored_parent_shell_ready, zox_tst_colored_parent_shell_check, 30);
    zox_tst_set_setup("wfc", NULL, 1);
    zox_tst_add("face_view", zox_tst_face_view_ready, zox_tst_face_view_check, 60);
    zox_tst_set_setup("face_view", zox_tst_face_view_setup, 1);
    zox_tst_set_app("face_view");
    zox_tst_add("face_views", zox_tst_face_view_ready, NULL, 60);
    zox_tst_set_setup("face_views", zox_tst_face_views_setup, 1);
    zox_tst_set_app("face_views");
    zox_tst_set_tool("face_views");    // a stair block and a flight from the side, to look at
}
