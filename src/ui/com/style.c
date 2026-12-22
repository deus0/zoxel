// the ui style (fun/style.c): its children element styles, each tagged as the element it styles
zox_tag(UiStyle);
zox_tag(ElementStyleLink);  // an element -> its style (its kind's), a style change restyles it
zox_tag(UiStyleLinks);      // the ui style -> the canvases it styles
zox_tag(StylePick);         // an element style's child: one of its colours from a theme (eve/style.c)
zox_tag(GenerateStyle);  // a realm's theme to style the ui from: its work
zox_tag(PanelSurface);
zox_tag(PanelHeader);
zox_tag(PanelEntry);
zox_tag(PanelExit);
zox_tag(PanelInset);
zox_tag(PanelCaption);
zox_tag(WorkspaceSurface);

void zox_components_ui_style(ecs* world) {
    zoxd_tag(UiStyle);
    zoxd_nf_link(ElementStyleLink);
    zoxd_nf_links(UiStyleLinks);
    zoxd_tag(StylePick);
    zoxd_tag_event(GenerateStyle);
    zoxd_tag(PanelSurface);
    zoxd_tag(PanelHeader);
    zoxd_tag(PanelEntry);
    zoxd_tag(PanelExit);
    zoxd_tag(PanelInset);
    zoxd_tag(PanelCaption);
    zoxd_tag(WorkspaceSurface);
}
