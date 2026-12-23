zox_tag(Docked);
zox_tag(DockResizeHandle);   // a docked window's inner edge handle (ins/docks.c), not its window's own resize handles
zox_tag(DockPreview);
zox_tag(DockViewport);
zox_tag(DockDragLink);
zox_tag(DockTabs);          // the strip of tabs over the view (fun/tabs.c)
zox_tag(DockTab);           // what a tab shows
zox_tag(DockTabButton);
zox_tag(DockTabLink);       // a tab's button -> what it shows, gone with it

static void zox_components_docks(ecs* world) {
    zoxd_tag(Docked);
    zoxd_tag(DockResizeHandle);
    zoxd_tag(DockPreview);
    zoxd_tag(DockViewport);
    zoxd_nf_link(DockDragLink);
    zoxd_tag(DockTabs);
    zoxd_tag(DockTab);
    zoxd_tag(DockTabButton);
    zoxd_nf_link_owned(DockTabLink);
}
