zox_tag(Action);
zox_tag(ActionOwnUse);          // used by its own module's system off the trigger, not by Activate and its timers (a pal)
zoxc_entity(ActiveAction);
zoxc_state(ActiveActionDirty);
zoxc_byte(ActionIndex);
zox_tag(HeldAction);
zox_tag(ActionHeld);            // an action that's no item -> the realm's item held for it (a pal's ball)

void zox_components_actions(ecs* world) {
    zoxd_tag(Action);
    zoxd_tag(ActionOwnUse);
    zoxd_entity(ActiveAction);
    zoxd_state(ActiveActionDirty);
    zoxd_byte(ActionIndex);
    zoxd_tag(HeldAction);
    zoxd_nf_link(ActionHeld);
}
