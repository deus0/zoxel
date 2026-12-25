#include "link.c"
#include "traverse.c"
#include "views.c"
#include "split.c"
#include "layered.c"
#include "stream.c"
#include "dispose.c"

void zox_tsts_portals(ecs* world) {
    zox_tst_add("portal_link", zox_tst_portal_link_ready, NULL, 10);
    zox_tst_set_setup("portal_link", NULL, 1);
    zox_tst_add("portal_traverse", zox_tst_portal_traverse_ready, zox_tst_portal_traverse_check, 30);
    zox_tst_set_setup("portal_traverse", NULL, 1);
    zox_tst_add("portal_gone", zox_tst_portal_gone_ready, zox_tst_portal_gone_check, 20);
    zox_tst_set_setup("portal_gone", NULL, 1);
    zox_tst_add("portal_stream", zox_tst_portal_stream_ready, NULL, 10);
    zox_tst_set_setup("portal_stream", NULL, 1);
    zox_tst_add("portal_views", zox_tst_portal_views_ready, zox_tst_portal_views_check, 60);
    zox_tst_set_setup("portal_views", zox_tst_portal_views_setup, 1);
    zox_tst_set_args("portal_views", "--window 640x480");
    zox_tst_set_app("portal_views");
    zox_tst_add("portal_layered", zox_tst_portal_layered_ready, zox_tst_portal_layered_check, 60);
    zox_tst_set_setup("portal_layered", zox_tst_portal_views_setup, 1);
    zox_tst_set_args("portal_layered", "--window 640x480");
    zox_tst_set_app("portal_layered");
    zox_tst_set_manual("portal_layered");
    zox_tst_add("portal_dispose", zox_tst_portal_dispose_ready, zox_tst_portal_dispose_check, 60);
    zox_tst_set_setup("portal_dispose", zox_tst_portal_views_setup, 1);
    zox_tst_set_args("portal_dispose", "--window 640x480");
    zox_tst_set_app("portal_dispose");
    zox_tst_set_manual("portal_dispose");   // over 10 seconds
    zox_tst_add("portal_split", zox_tst_portal_split_ready, zox_tst_portal_split_check, 60);
    zox_tst_set_setup("portal_split", zox_tst_portal_views_setup, 1);
    zox_tst_set_args("portal_split", "--window 640x480");
    zox_tst_set_app("portal_split");
}
