#include "link.c"

void zox_tsts_portals(ecs* world) {
    zox_tst_add("portal_link", zox_tst_portal_link_ready, zox_tst_portal_link_check, 10);
    zox_tst_set_setup("portal_link", NULL, 1);
}
