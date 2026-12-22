zox_tag(CaveWorm);                          // a tunnel, a child of its region
zox_tag(CaveMouth);                         // a worm whose first segment opens to the sky
zoxc_arrayd(CaveSegments, CaveSegment);     // a worm's path, each segment from the end of the one before
zox_tag(GenerateCaves);                     // a region's worms to plan (sys/spawn.c), a terrain chunk's to carve
                                            //  (sys/chunks.c): its work

void zox_components_caves(ecs* world) {
    zoxd_tag(CaveWorm);
    zoxd_tag(CaveMouth);
    zoxd_arrayd(CaveSegments);
    zoxd_tag_event(GenerateCaves);
}
