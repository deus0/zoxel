zox_tag(Element3);
zox_tag(RayThrough);         // a canvas3 the rays pass through, shown only (the stat bars on a wrist: its hand's ray)
zoxc_float2(DistanceFade);   // a canvas3 faded by its distance to the camera drawing it: whole to x metres, gone at y

void zoxd_components_elemments3(ecs* world) {
    zoxd_tag(Element3);
    zoxd_tag(RayThrough);
    zoxd_float2(DistanceFade);
}