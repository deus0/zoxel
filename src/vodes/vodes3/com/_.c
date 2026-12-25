zox_tag(WorldBlock);
zox_tag(BlockSpawned);
zox_tag(VodeFire);             // a burning block's flames, its vode's child (eve/fire.c)
zox_tag(UpdateVodesLod);       // a chunk with vodes at a new distance: their lods to set (sys/lods.c)
zox_tag(DespawnVodes);         // one whose vodes are out of range: to go (sys/despawn.c)

// smashable blocks (BlockSmash, fun/smash.c)
zoxc_float3(SmashHit);         // a damaged one's vode: where it was last hit, in the world
zoxc_byte(SmashChips);         // its gaps' last frame whose voxels flew off as chips
zox_tag(SmashBreak);           // its voxel went: its vode to fall apart (smash_break_system)
zox_tag(SmashPiece);           // a piece of one, falling
zox_tag(SmashFrom);            // a piece: the vode it broke off, there till it's drawn

// its settings, each its own tag (a setting's observer finds it by it, not its name)
zox_tag(SettingNoVodes);
zox_tag(SettingVoxCracks);

void zox_components_vodes3(ecs* world) {
    zoxd_tag(SettingNoVodes);
    zoxd_tag(SettingVoxCracks);

    zoxd_tag(WorldBlock);
    zoxd_float3(SmashHit);
    zoxd_byte(SmashChips);
    zoxd_tag(SmashBreak);
    zoxd_tag(SmashPiece);
    zoxd_nf_link(SmashFrom);
    zoxd_nf_tag(BlockSpawned);
    zoxd_tag(VodeFire);
    zoxd_tag_event(UpdateVodesLod);
    zoxd_tag_event(DespawnVodes);
}
