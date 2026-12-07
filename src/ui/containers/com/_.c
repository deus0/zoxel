zox_tag(DataUI);
zox_tag(DataMouse);
zoxc_function(DataStack, byte, ecs*, entity, entity);

void zox_components_ui_containers(ecs* world) {
    zoxd_tag(DataUI);
    zoxd_tag(DataMouse);
    zoxd(DataStack);
}
