// the ui style (fun/style.c): its children element styles, each tagged as the element it styles
zox_tag(UiStyle);
zox_tag(ElementStyleLink);  // an element -> its style (its kind's), a style change restyles it
zox_tag(UiStyleLinks);      // the ui style -> the canvases it styles
zox_tag(StylePick);         // an element style's child: one of its colours from a theme (eve/style.c)
zox_tag(GenerateStyle);  // a realm's theme to style the ui from: its work
zox_tag(PanelSurface);      // styles of a workspace of panels (elements2/ins/panel.c): a card
zox_tag(PanelHeader);       // its title
zox_tag(PanelEntry);        // where it starts
zox_tag(PanelExit);         // where it ends
zox_tag(PanelInset);        // a field or an image sunk in it
zox_tag(PanelCaption);      // a row's label
zox_tag(WorkspaceSurface);  // what the panels are on, its dots the outline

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
