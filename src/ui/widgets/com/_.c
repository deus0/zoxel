#include "virtual_list.c"
// Most
zox_tag(MapText);       // the input map on while a text field is focused (fun/input.c)
zox_tag(Label);
zox_tag(Button);
zox_tag(ButtonDisabled);    // a button that can't be clicked, its style (a list's disabled rows)
zox_tag(IconLabel);         // an icon's count, its style
zox_tag(Popup3);            // a popup in the world, its style (its fill is its caller's)
zox_tag(ElementHandle);     // a slider's or scrollbar's handle, its style
zox_tag(Elementbar);
zox_tag(BarFront);
zox_tag(DragResizes);
// Slider
zoxc_float2(SlideBounds);
zoxc(SliderLabel, const char*);
// Toggle
zox_tag(Toggle);
zox_tag(ToggleLink);
// a toggle group (fun/toggle_group.c): a toggle and its panel's entities, linked, shown while it's on
zox_tag(ToggleGroup);
zox_tag(ToggleGroupLinks);
// Frames
zox_tag(Frame);
zox_tag(LitFrame);          // it stands out while it's active (sys/lit.c)
zox_tag(Icon);
zox_tag(IconOverlay);
zox_tag(IconOn);            // an icon whose data's on (a skill, a pal out): blocks march round its slot (sys/shine.c)
zox_tag(IconShine);         // one of those
zoxc_byte(IconType);
zoxc_byte(IconIndex);
zox_tag(LabelPrefabLink);
zox_tag(FramePrefabLink);
// Scroll
zox_tag(Scrollview);
zox_tag(HorizontalScrollbar);
zox_tag(Scrollbar);
zox_tag(ScrollbarHandle);
zox_tag(ScrollviewLink);
zox_tag(ListUILink);
zox_tag(FoldOwnerLink);
zox_tag(FoldArrow);
zox_tag(Unfolded);
zoxc(OptionLabel, const char*);

zox_tag(Dropdown);
zox_tag(DropdownSelectedLink);
zox_tag(ItemListCanvas);
zox_tag(OpenItemList);
zox_tag(ItemListPopup);
zox_tag(ItemListItem);
zox_tag(ItemListDisabled);
zoxc_byte(ItemListChecked);
zox_tag(ItemListTick);
zox_tag(Menu);
zox_tag(ContextMenu);    // a right click's menu: deleted once it closes (ins/context_menu.c)
zox_tag(Menubar);
// Pan views (fun/pan.c): a freeform list right dragged to pan, its wheel zooms everything in it
zox_tag(ListPannable);
zoxc_float(ListZoom);
zox_tag(PanDraggerLink);    // the pointer zevice right dragging it
zoxc_int4(PanBase);         // in a pan view at zoom 1: an element's LayoutPosition and LayoutSize, a line's ends
zoxc_int(PanGridPeriod);    // the spacing in the grid's current texture
zoxc_int2(PanFontSize);     // in a pan view at zoom 1: a fitted text's TextFitFontSize and TextFitWidth
zox_tag(PanFixedSize);      // in a pan view: only its place zooms, it and its insides keep their size (a menu)
zox_tag(ScaleToFit);        // its contents scale with its size, by the least of it over its PanBase size (sys/pan.c)
zoxc_int(PanMoved);         // how far its right drag has moved: a right click released without moving opens its menu
zoxc_int2(PanMenuPoint);        // a pan view's last right click (its RightClick, Clicker the player), at zoom 1

void zox_components_widgets(ecs *world) {
    zox_components_virtual_list(world);
    zoxd_tag(MapText);
    zoxd_tag(Dropdown);
    zoxd_nf_link(DropdownSelectedLink);
    zoxd_nf_link(ItemListCanvas);
    zoxd_nf_link(OpenItemList);
    zoxd_tag(ItemListPopup);
    zoxd_tag(ItemListItem);
    zoxd_tag(ItemListDisabled);
    zoxd_byte(ItemListChecked);
    zoxd_tag(ItemListTick);
    zoxd_tag(Menu);
    zoxd_tag(ContextMenu);
    zoxd_tag(Menubar);
    zoxd_tag(ListPannable);
    zoxd_float(ListZoom);
    zoxd_nf_link(PanDraggerLink);
    zoxd_int4(PanBase);
    zoxd_int(PanGridPeriod);
    zoxd_int2(PanFontSize);
    zoxd_tag(PanFixedSize);
    zoxd_tag(ScaleToFit);
    zoxd_int(PanMoved);
    zoxd_int2(PanMenuPoint);
    zoxd_tag(Label);
    zoxd_tag(Button);
    zoxd_tag(ButtonDisabled);
    zoxd_tag(IconLabel);
    zoxd_tag(Popup3);
    zoxd_tag(ElementHandle);
    zoxd_tag(Icon);
    zoxd_tag(Frame);
    zoxd_tag(LitFrame);
    zoxd_tag(IconOverlay);
    zoxd_nf_tag(IconOn);
    zoxd_tag(IconShine);
    zoxd_tag(Elementbar);
    zoxd_tag(BarFront);
    zoxd_tag(DragResizes);
    zoxd_byte(IconType);
    zoxd_byte(IconIndex);
    zoxd_nf_link(LabelPrefabLink);
    zoxd_nf_link(FramePrefabLink);
    zoxd_float2(SlideBounds);
    zoxd(SliderLabel);
    zoxd_tag(Scrollview);
    zoxd_tag(HorizontalScrollbar);
    zoxd_tag(Scrollbar);
    zoxd_tag(ScrollbarHandle);
    zoxd_nf_link(ScrollviewLink);
    zoxd_nf_link(ListUILink);
    zoxd_tag(Toggle);
    zoxd_nf_link(ToggleLink);
    zoxd_tag(ToggleGroup);
    zoxd_nf_links(ToggleGroupLinks);
    zoxd_nf_link(FoldOwnerLink);
    zoxd_tag(FoldArrow);
    zoxd_nf_links(Unfolded);
    zoxd(OptionLabel);
}
