zox_tag(Shape3);
zox_tag(Shape3Union);
zox_tag(Shape3InputLink);
// zox_tag(Cube);
zoxc_byte3(Shape3Position);
zoxc_byte3(Shape3Size);
zoxc_float3(Shape3Scale);

void zox_components_shapes3(ecs* world) {
    zoxd_tag(Shape3);
    zoxd_tag(Shape3Union);
    zoxd_nf_link(Shape3InputLink);
    // zoxd_tag(Cube);
    zoxd_byte3(Shape3Position);
    zoxd_byte3(Shape3Size);
    zoxd_float3(Shape3Scale);
}
