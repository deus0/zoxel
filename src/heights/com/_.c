zox_tag(GenerateHeights);   // a tunk's height map to make (sys/maps.c): its work
zox_tag(GenerateLandfill);  // a terrain chunk's ground to fill (sys/landfill.c): its work, its first step

void zox_components_heights(ecs* world) {
    zoxd_tag_event(GenerateHeights);
    zoxd_tag_event(GenerateLandfill);
}
