zoxc_arrayd(VegetationMap, byte);
zox_tag(GenerateVegetation);    // a tunk's vegetation map to make (sys/maps.c), a terrain chunk's plants
                                //  (sys/chunks.c): its work

void zox_components_vegetation(ecs* world) {
    zoxd_arrayd(VegetationMap);
    zoxd_tag_event(GenerateVegetation);
}