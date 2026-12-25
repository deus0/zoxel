zox_tag(MenuPals);              // the window
zox_tag(MenuPalViewer);         // the viewer
zox_tag(PalsWindow);            // either
zox_tag(PalViewSlot);           // the viewer's slot: the pal in it's (DataLink) the one it shows
zox_tag(PalViewerButton);       // opens the viewer
zox_tag(PalPortrayed);          // window -> the pal its portrait's of
// its parts, fixed: what they show changes (refresh.c), so what's selected stays and a resize keeps
zoxc_uint(PalCell);             // an icon of its grid, its place in the collection
zox_tag(PalsCountText);
zox_tag(PalPortrait);           // the frame its model's in
zox_tag(PalNameText);
zox_tag(PalFactsText);
zox_tag(PalHealthBar);
zox_tag(PalHealthText);
zox_tag(PalFrame);              // the style of a frame with a pal in it
zox_tag(PalPartyPanel);         // one that's out, under the player's stats (party.c), linked to it
zox_tag(PalPartyOf);
zox_tag(PalPartyIcon);
zox_tag(ActionPals);            // the key: all of them in, or out

void zox_components_pals_ui(ecs* world) {
    zoxd_tag(MenuPals);
    zoxd_tag(MenuPalViewer);
    zoxd_tag(PalsWindow);
    zoxd_tag(PalViewerButton);
    zoxd_tag(PalViewSlot);
    zoxd_nf_link(PalPortrayed);
    zoxd_uint(PalCell);
    zoxd_tag(PalsCountText);
    zoxd_tag(PalPortrait);
    zoxd_tag(PalNameText);
    zoxd_tag(PalFactsText);
    zoxd_tag(PalHealthBar);
    zoxd_tag(PalHealthText);
    zoxd_tag(PalFrame);
    zoxd_tag(PalPartyPanel);
    zoxd_nf_link(PalPartyOf);
    zoxd_tag(PalPartyIcon);
    zoxd_tag(ActionPals);
}
