zox_tag(Mountain);
zoxc_byte(MountainType);
zox_tag(GenerateMountains);     // a region's mountains to place (sys/spawn.c), a tunk's to draw (sys/maps.c): its work

void zox_components_mountains(ecs* world) {
    zoxd_tag(Mountain);
    zoxd_byte(MountainType);
    zoxd_tag_event(GenerateMountains);
}
