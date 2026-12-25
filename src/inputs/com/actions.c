// Actions: what an input means (jump, pause), not what's pressed (doc/engine/inputs.md)
//  - an action's kind is a tag, of the module that owns the meaning (the general ones here, a game's in the game)
//  - a player's InputActions has them as its children: zevices with their tag, a ZeviceButton or a ZeviceStick
//  - a map (a context) is a tag too, its InputBindings the tag's children; an InputActions links the maps that are on
zox_tag(InputActions);
zox_tag(InputBinding);          // a source (DeviceLink, ZeviceLink, DeviceButtonType) and the action it presses
zox_tag(InputBindingLocked);    // only counts while its device's mouse is locked (MouseLock)
zox_tag(InputActionLink);       // a binding's action, by its tag
zox_tag(InputMapLinks);         // the maps that are on, by their tags
zoxc_byte(InputMapPriority);    // on a map: of those on, the highest binding a source takes it, lower ones never see it
zox_tag(ActionMove);            // sticks
zox_tag(ActionLook);
zox_tag(ActionRun);             // buttons
zox_tag(ActionCrouch);
zox_tag(ActionCrouchToggle);
zox_tag(ActionJump);
zox_tag(ActionRise);
zox_tag(ActionSink);
zox_tag(ActionPrimary);
zox_tag(ActionUse);
zox_tag(ActionPause);
zox_tag(ActionMenus);
zox_tag(MapGlobal);             // always on, under the others
zox_tag(MapGameplay);           // the player playing
zox_tag(MapMenus);              // its menus up
zox_tag(MapDialogue);           // talking

void zox_components_input_actions(ecs* world) {
    zoxd_tag(InputActions);
    zoxd_tag(InputBinding);
    zoxd_tag(InputBindingLocked);
    zoxd_nf_link(InputActionLink);
    zoxd_tag(InputMapLinks);        // fragments: one put off twice in a merge aborts a non fragmenting one (flecs)
    zoxd_byte(InputMapPriority);
    zoxd_tag(ActionMove);
    zoxd_tag(ActionLook);
    zoxd_tag(ActionRun);
    zoxd_tag(ActionCrouch);
    zoxd_tag(ActionCrouchToggle);
    zoxd_tag(ActionJump);
    zoxd_tag(ActionRise);
    zoxd_tag(ActionSink);
    zoxd_tag(ActionPrimary);
    zoxd_tag(ActionUse);
    zoxd_tag(ActionPause);
    zoxd_tag(ActionMenus);
    zoxd_tag(MapGlobal);
    zoxd_tag(MapGameplay);
    zoxd_tag(MapMenus);
    zoxd_tag(MapDialogue);
}
