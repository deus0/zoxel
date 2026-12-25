zox_tag(MainMenuRealm);         // the main menu's realm, its game's child
zox_tag(GenerateMenuBlocks);    // its steps (sys/): its blocks and walker's kind to spawn
zox_tag(GenerateMenuHalls);     // then its halls and who walks them

void zox_components_zoxel_menu(ecs* world) {
    zoxd_tag(MainMenuRealm);
    zoxd_tag_event(GenerateMenuBlocks);
    zoxd_tag_event(GenerateMenuHalls);
}
