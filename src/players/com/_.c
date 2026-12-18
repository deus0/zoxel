zox_tag(Player);
zox_tag(PlayerCharacter);
zox_tag(Player2);
zox_tag(Player3);
zoxc_byte(PlayerState);
zoxc_state(PlayerStateDirty);
zoxc_byte(PlayerStateTarget);  // the next state, set from observers (the Dirty is on there), player_state_system applies and removes it
zoxc_double(PlayerStateTimer);
zoxc_double(PlayerRespawn);
zoxc_float3(SpawnPosition);    // a new game's character spawns here, not in a town (i.e. joining a room: its host's)
zoxc_float3(HomePosition);     // a player's bed respawn, or an npc's spawn that wandering leashes back to
zox_tag(PlayerLinks);      // links to many players, i.e. from a game
zox_tag(PlayerLink);
zox_tag(PlayersReady);

void zox_components_players(ecs* world) {
    zoxd_tag(Player);
    zoxd_tag(Player2);
    zoxd_tag(Player3);
    zoxd_tag(PlayerCharacter);
    zoxd_byte(PlayerState);
    zoxd_state(PlayerStateDirty);
    zoxd_byte(PlayerStateTarget);
    zoxd_double(PlayerStateTimer);
    zoxd_double(PlayerRespawn);
    zoxd_float3(SpawnPosition);
    zoxd_float3(HomePosition);
    zox_add(zox_id(HomePosition), Saved);    // its bed, saved on its character (controllers3 character_journal.c)
    zoxd_nf_links(PlayerLinks);
    zoxd_nf_link(PlayerLink);
    zoxd_nf_tag(PlayersReady);
}
