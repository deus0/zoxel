void zox_events_zoxel_colors(ecs* world) {
    zox_observer(realm_preview_theme_event, EcsOnSet, [in] core.Seed, [none] huds.MenuNewRealm);
    zox_on_add(main_menu_theme_event, [none] huds.MenuMain);
}
