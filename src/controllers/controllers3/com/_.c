// zox_tag(Player3D)
zox_tag(Character3Player);
zoxc_float3(Movement3);
// the player character's journal (game/character_journal.c), each its immediate system's work
zox_tag(CharacterJournalLoad);      // on a player: load its saved character
zox_tag(CharacterJournalFailed);    // on a player: its journal didn't load, the game ends, the menu says so
zox_tag(CharacterJournalBind);      // on a character: start its journal (a new one)
zox_tag(CharacterJournalUnload);    // on a character: save and remove it (the game ends, a respawn)
zox_tag(Respawning);                // on a player: its next character is a respawn (game/respawn.c), until it spawns

// what a player does with its actionbar and camera (inputs, Actions)
zox_tag(ActionStepNext);
zox_tag(ActionStepBack);
zox_tag(ActionPick);        // its stick: the place picked, from 0
zox_tag(ActionCameraMode);
zox_tag(ActionFreeCamera);

// its settings, each its own tag (a setting's observer finds it by it, not its name)
zox_tag(SettingAutoJump);
zox_tag(SettingPhysicsTurn);

void zox_components_controllers3D(ecs *world) {
    zoxd_tag(ActionStepNext);
    zoxd_tag(ActionStepBack);
    zoxd_tag(ActionPick);
    zoxd_tag(ActionCameraMode);
    zoxd_tag(ActionFreeCamera);
    zoxd_tag(SettingAutoJump);
    zoxd_tag(SettingPhysicsTurn);

    // zoxd_tag(Player3D)
    zoxd_tag(Character3Player);
    zoxd_float3(Movement3);
    zoxd_tag(CharacterJournalLoad);
    zoxd_tag(CharacterJournalFailed);
    zoxd_tag(CharacterJournalBind);
    zoxd_tag(CharacterJournalUnload);
    zoxd_tag(Respawning);
}