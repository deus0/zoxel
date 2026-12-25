zox_tag(ItemZoxball);           // an item: a stack of a kind of zoxball (its Color, ZoxballPower, models), one thrown a use
zoxc_float(ZoxballHandEmpty);   // a held ball's mesh: seconds it's hidden yet, the thrown one out of that hand
zoxc_float(ZoxballPower);       // a kind's: times the chance it holds what it hits
zox_tag(ZoxballLidModel);       // a kind -> its two halves' models (ins/model.c)
zox_tag(ZoxballBaseModel);

zox_tag(Zoxball);
// a ball's stages, one at a time (zoxball_stage), each its system
zox_tag(ZoxballInHand);         // through the throw's windup
zox_tag(ZoxballFlying);
zox_tag(ZoxballMissed);         // hit nothing it can hold: lies there, fizzles
zox_tag(ZoxballCatching);       // sprung back off its hit, open, drawing it in
zox_tag(ZoxballDropping);       // shut, falling to the ground
zox_tag(ZoxballDeciding);       // wobbling
zox_tag(ZoxballSealed);         // caught, waiting to be picked up, no one's till then
zox_tag(ZoxballCollecting);     // on its way to its thrower
zox_tag(ZoxballSettling);       // thrown with a pal in it, landed: rolls to rest, opens, it's out
zox_tag(ZoxballBeaming);        // held up open, drawing its pal back in
zoxc_float(ZoxballTime);        // seconds into its stage, its clock's
zoxc_float3(ZoxballFrom);       // where it was last frame flying, or where a stage's motion began
zoxc_float3(ZoxballTo);
zoxc_float(ZoxballOpen);        // its lid, 0 shut to 1 wide open
zoxc_float2(ZoxballTilt);       // over about the ground under it, radians: side to side, front to back
zoxc_float(ZoxballGlow);        // over its own brightness, fading
zoxc_byte(ZoxballBeats);        // wobbles so far
zoxc_byte(ZoxballHolds);        // wobbles it holds through, rolled as it settles
zox_tag(ZoxballLid);            // its halves, its children
zox_tag(ZoxballBase);
zox_tag(ZoxballWorld);          // ball -> its terrain, gone with it
zox_tag(ZoxballStack);          // ball -> the stack it's from, one less as it's thrown
zox_tag(ZoxballCaptive);        // ball -> who's in it
zox_tag(ZoxballPal);            // ball -> the pal it's thrown to bring out, or drawing back in
zox_tag(ZoxballFoe);            // ball -> who it hit on its way, its pal's to fight

// a pal: a caught character, whose it is and what of it's kept (Saved), the rest its own components
zox_tag(PalOwner);              // -> its owner, a player (whichever character's theirs), or a character without one
zoxc_uint(PalOrder);            // its place in its owner's collection, in the order they're caught
zoxc_uint(PalBall);              // the kind of ball it was caught with, by its name (pal_ball_key), 0 none known
zox_tag(PalSummoned);           // out in the world by its owner, or on its way; without it, away (disabled)
zoxc_byte(PalLimit);            // an owner's, how many can be out at once, the setting's without it
zoxc_byte(PalSlot);             // its slot of its owner's action bar, from 1, 0 none (fun/slot.c)
zoxc_uint(PalPlace);             // its slot of its owner's box, from 1, 0 none yet (fun/box.c)
zox_tag(PalBox);                // a player's child, those slots
zox_tag(PalViewSlot);           // the viewer's slot (ui/viewer.c): the pal in it's (DataLink) the one it shows
zox_tag(PalIcon);
zox_tag(PalIconOf);             // a texture -> the pal it's the icon of, gone with it (fun/icon.c)
zoxc_double(PalUsedAt);         // last used from there
zoxc_double(PalStoredAt);       // when it was put away: it rests from then
zoxc_double(PalRestUntil);      // fainted, it doesn't come out before this
zoxc_float(PalRecalled);        // seconds into going back in (sys/recall.c)
zoxc_float(PalStuck);           // seconds it's wanted to move and hasn't (sys/follow.c)
zoxc_float(PalDressing);        // seconds into being dressed (sys/dress.c)
zox_tag(PalUndressable);        // it couldn't be
zox_tag(PalKind);               // a realm's character kind its pals' journals can name (fun/save.c)
// the journals' events (sys/journal.c), each gone once it's acted on
zox_tag(PalJournalBind);        // newly caught: its journal to begin
zox_tag(PalIconWanted);         // away, its icon to make if it has none (sys/journal.c)
zox_tag(PalStored);             // just put away: written as it is
zox_tag(PalCalled);             // loaded, it was out: out again once its owner's standing there
zox_tag(PalsLoaded);            // a player's are back from their journals, this game
zoxc_double(PalsUnload);        // a player's game ended then: theirs saved and removed
zox_tag(SettingPalLimit);
zox_tag(PalCaptive);            // a character a ball has hold of: no other takes it
zoxc_float3(PalSpot);           // where a captive stood, and lands again
zoxc_float3(PalFrom);           // out of a ball from here
zoxc_float(PalReleased);        // seconds since it came out, till it lands (sys/release.c)

void zox_components_pals(ecs* world) {
    zoxd_tag(ItemZoxball);
    zoxd_float(ZoxballHandEmpty);
    zoxd_float(ZoxballPower);
    zoxd_nf_link(ZoxballLidModel);
    zoxd_nf_link(ZoxballBaseModel);
    zoxd_tag(Zoxball);
    zoxd_tag(ZoxballInHand);
    zoxd_tag(ZoxballFlying);
    zoxd_tag(ZoxballMissed);
    zoxd_tag(ZoxballCatching);
    zoxd_tag(ZoxballDropping);
    zoxd_tag(ZoxballDeciding);
    zoxd_tag(ZoxballSealed);
    zoxd_tag(ZoxballCollecting);
    zoxd_tag(ZoxballSettling);
    zoxd_tag(ZoxballBeaming);
    zoxd_float(ZoxballTime);
    zoxd_float3(ZoxballFrom);
    zoxd_float3(ZoxballTo);
    zoxd_float(ZoxballOpen);
    zoxd_float2(ZoxballTilt);
    zoxd_float(ZoxballGlow);
    zoxd_byte(ZoxballBeats);
    zoxd_byte(ZoxballHolds);
    zoxd_nf_link(ZoxballLid);
    zoxd_nf_link(ZoxballBase);
    zoxd_nf_link_owned(ZoxballWorld);
    zoxd_nf_link(ZoxballStack);
    zoxd_nf_link(ZoxballCaptive);
    zoxd_nf_link(ZoxballPal);
    zoxd_nf_link(ZoxballFoe);
    zoxd_nf_link(PalOwner);
    zoxd_uint(PalOrder);
    zoxd_uint(PalBall);
    zoxd_tag(PalSummoned);
    zoxd_byte(PalLimit);
    zoxd_byte(PalSlot);
    zoxd_uint(PalPlace);
    zoxd_tag(PalBox);
    zoxd_tag(PalViewSlot);
    zoxd_tag(PalIcon);
    zoxd_nf_link_owned(PalIconOf);
    zoxd_double(PalUsedAt);
    zoxd_double(PalStoredAt);
    zoxd_double(PalRestUntil);
    zoxd_float(PalRecalled);
    zoxd_float(PalStuck);
    zoxd_float(PalDressing);
    zoxd_tag(PalUndressable);
    zoxd_tag(PalKind);
    zoxd_tag(PalJournalBind);
    zoxd_tag(PalIconWanted);
    zoxd_tag(PalStored);
    zoxd_tag(PalCalled);
    zoxd_tag(PalsLoaded);
    zoxd_double(PalsUnload);
    zoxd_tag(SettingPalLimit);
    zox_add(zox_id(PalOrder), Saved);
    zox_add(zox_id(PalBall), Saved);
    zox_add(zox_id(PalSummoned), Saved);
    zox_add(zox_id(PalSlot), Saved);
    zox_add(zox_id(PalPlace), Saved);
    zoxd_tag(PalCaptive);
    zoxd_float3(PalSpot);
    zoxd_float3(PalFrom);
    zoxd_float(PalReleased);
}
