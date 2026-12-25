zox_tag(DataUI);
zox_tag(DataMouse);
zox_tag(DataHeldFrom);             // on a DataMouse: the slot what it holds was picked up from (data_ui_return_held)
zox_tag(DataHeldShown);            // what it holds was picked up from no slot, only shown there (a pal's window)
zoxc_entity(FrameDataKind);  // on an element style: the data (its tag, i.e. Item) whose frames it is (sys/frame.c)
zoxc_function(DataStack, byte, ecs*, entity, entity);

void zox_components_ui_containers(ecs* world) {
    zoxd_tag(DataUI);
    zoxd_tag(DataMouse);
    zoxd_nf_link(DataHeldFrom);
    zoxd_tag(DataHeldShown);
    zoxd_entity(FrameDataKind);
    zoxd(DataStack);
}
