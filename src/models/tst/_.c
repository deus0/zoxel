#include "model_views.c"
#include "nodes.c"
#include "shape_node.c"
#include "scatter_node.c"
#include "shapes.c"
#include "model_shapes.c"
#include "gpu_mesh_views.c"
#include "furniture.c"
#include "chest_mask.c"
#include "vox_import.c"
#include "vox_wide.c"
#include "vox_export.c"
#include "grass_tufts.c"
#include "block_vox_graphs.c"
#include "surfaces.c"
#include "block_motif.c"
#include "gravity_cube_model.c"
#include "vox_see_through.c"
#include "colored_parent.c"
#include "vox_crack.c"
#include "vox_gaps.c"
#include "face_view.c"
#include "potion.c"
#include "vox_size.c"
#include "sword.c"
#include "icons.c"

void zox_tsts_models() {
    zox_tsts_wfc();
    zox_tst_add("vox_crack", zox_tst_vox_crack_ready, zox_tst_vox_crack_check, 30);
    zox_tst_add("vox_gaps", zox_tst_maths_ready, zox_tst_vox_gaps_check, 30);
    zox_tst_add("model_nodes", zox_tst_model_nodes_ready, zox_tst_model_nodes_check, 30);
    zox_tst_add("model_shape_node", zox_tst_model_shape_node_ready, zox_tst_model_shape_node_check, 30);
    zox_tst_add("model_scatter_node", zox_tst_model_scatter_node_ready, zox_tst_model_scatter_node_check, 30);
    zox_tst_set_setup("model_scatter_node", NULL, 1);
    zox_tst_set_setup("model_shape_node", NULL, 1);
    zox_tst_add("model_run_values", zox_tst_model_run_values_ready, zox_tst_model_run_values_check, 30);
    zox_tst_set_setup("model_run_values", NULL, 1);
    zox_tst_add("model_snapshots", zox_tst_model_snapshots_ready, zox_tst_model_snapshots_check, 30);
    zox_tst_set_setup("model_snapshots", NULL, 1);
    zox_tst_add("model_graph_save", zox_tst_model_graph_save_ready, zox_tst_model_graph_save_check, 30);
    zox_tst_set_setup("model_graph_save", NULL, 1);
    zox_tst_set_setup("model_nodes", NULL, 1);
    zox_tst_add("model_views", zox_tst_model_views_ready, zox_tst_model_views_check, 60);
    zox_tst_set_args("model_views", "--window 128x128");
    zox_tst_add("instance_views", zox_tst_instance_views_ready, zox_tst_model_views_check, 60);
    zox_tst_set_args("instance_views", "--window 128x128");
    zox_tst_set_setup("model_views", zox_tst_views_setup, 1);
    zox_tst_set_setup("instance_views", zox_tst_views_setup, 1);
    zox_tst_set_app("model_views");
    zox_tst_set_app("instance_views");
    zox_tst_add("furniture_models", zox_tst_furniture_models_ready, zox_tst_furniture_models_check, 60);
    zox_tst_add("chest_mask", zox_tst_chest_mask_ready, zox_tst_chest_mask_check, 30);
    zox_tst_add("potion_level", zox_tst_potion_level_ready, zox_tst_potion_level_check, 30);
    zox_tst_set_setup("potion_level", NULL, 1);
    zox_tst_add("model_icons", zox_tst_model_icons_ready, zox_tst_model_icons_check, 60);
    zox_tst_set_setup("model_icons", NULL, 1);
    zox_tst_add("model_shapes", zox_tst_model_shapes_ready, zox_tst_model_shapes_check, 30);
    zox_tst_set_setup("model_shapes", NULL, 1);
    zox_tst_add("sword_model", zox_tst_sword_model_ready, zox_tst_sword_model_check, 30);
    zox_tst_set_setup("sword_model", NULL, 1);
    zox_tst_add("gravity_cube_model", zox_tst_gravity_cube_model_ready, zox_tst_gravity_cube_model_check, 60);
    zox_tst_set_setup("gravity_cube_model", NULL, 1);
    zox_tst_set_setup("furniture_models", NULL, 1);
    zox_tst_add("vox_export", vox_export_ready, vox_export_check, 15);
    zox_tst_add("vox_import", zox_tst_vox_import_ready, zox_tst_vox_import_check, 30);
    zox_tst_set_setup("vox_import", zox_tst_renderer_setup_or(NULL), 1);
    zox_tst_set_app("vox_import");
    zox_tst_add("vox_wide", zox_tst_vox_wide_ready, zox_tst_vox_wide_check, 30);
    zox_tst_add("grass_tufts", zox_tst_grass_tufts_ready, zox_tst_grass_tufts_check, 30);
    zox_tst_add("block_vox_graphs", zox_tst_block_vox_graphs_ready, zox_tst_block_vox_graphs_check, 30);
    zox_tst_set_args("block_vox_graphs", "--window 128x128");
    zox_tst_add("block_motif", zox_tst_block_motif_ready, zox_tst_block_motif_check, 30);
    zox_tst_add("furniture_surfaces", zox_tst_furniture_surfaces_ready, zox_tst_furniture_surfaces_check, 30);
    zox_tst_add("vox_see_through", zox_tst_vox_see_through_ready, zox_tst_vox_see_through_check, 30);
    zox_tst_add("vox_size", zox_tst_vox_size_ready, zox_tst_vox_size_check, 30);
    zox_tst_set_manual("vox_size");
    zox_tst_set_setup("vox_size", NULL, 1);
    zox_tst_add("slime_view", zox_tst_slime_view_ready, zox_tst_model_views_check, 60);
    zox_tst_set_args("slime_view", "--window 128x128");
    zox_tst_set_setup("slime_view", zox_tst_views_setup, 1);
    zox_tst_set_app("slime_view");
    zox_tst_add("colored_parent", zox_tst_colored_parent_ready, zox_tst_colored_parent_check, 30);
    zox_tst_add("colored_parent_shell", zox_tst_colored_parent_shell_ready, zox_tst_colored_parent_shell_check, 30);
    zox_tst_add("face_view", zox_tst_face_view_ready, zox_tst_face_view_check, 60);
    zox_tst_set_args("face_view", "--window 640x360");    // its layout needs the room
    zox_tst_set_setup("face_view", zox_tst_face_view_setup, 1);
    zox_tst_set_app("face_view");
    zox_tst_add("face_views", zox_tst_face_view_ready, NULL, 60);
    zox_tst_set_setup("face_views", zox_tst_face_views_setup, 1);
    zox_tst_set_app("face_views");
    zox_tst_set_tool("face_views");    // a stair block and a flight from the side, to look at
}
