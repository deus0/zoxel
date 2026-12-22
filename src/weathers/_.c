// Weather conditions and their ECS tags.
zox_tag(Weather);

void import_weathers(ecs* world) {
    zox_module(weathers);
    zoxd_tag(Weather);
}
