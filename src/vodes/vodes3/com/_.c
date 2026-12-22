zox_tag(WorldBlock);
zox_tag(BlockSpawned);
zox_tag(UpdateVodesLod);       // a chunk with vodes at a new distance: their lods to set (sys/lods.c)
zox_tag(DespawnVodes);         // one whose vodes are out of range: to go (sys/despawn.c)

// its settings, each its own tag (a setting's observer finds it by it, not its name)
zox_tag(SettingNoVodes);
zox_tag(SettingVoxCracks);

void zox_components_vodes3(ecs* world) {
    zoxd_tag(SettingNoVodes);
    zoxd_tag(SettingVoxCracks);

    zoxd_tag(WorldBlock);
    zoxd_nf_tag(BlockSpawned);
    zoxd_tag_event(UpdateVodesLod);
    zoxd_tag_event(DespawnVodes);
}
