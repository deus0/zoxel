zox_tag(WorldBlock);
zox_tag(BlockSpawned);

// its settings, each its own tag (a setting's observer finds it by it, not its name)
zox_tag(SettingNoVodes);
zox_tag(SettingVoxCracks);

void zox_components_vodes3(ecs* world) {
    zoxd_tag(SettingNoVodes);
    zoxd_tag(SettingVoxCracks);

    zoxd_tag(WorldBlock);
    zoxd_nf_tag(BlockSpawned);
}
