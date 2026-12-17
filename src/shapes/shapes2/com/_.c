zox_tag(Shape2);
zox_tag(Shape2Union);       // its children's union
zox_tag(Shape2MemberLinks);
zox_tag(Shape2InputLink);   // a scale's input
zox_tag(Shape2Circle);      // a box leaf drawn as a circle about its centre, Shape2Radius
zox_tag(Shape2Triangle);    // a box leaf drawn as a triangle, its point at its top (its last row) centre
zoxc_float2(Shape2Position);    // its lower corner, a fraction of the texture
zoxc_float2(Shape2Size);
zoxc_float2(Shape2Scale);
zoxc_float(Shape2Radius);       // a circle's, a fraction of the texture's height

void zox_components_shapes2(ecs* world) {
    zoxd_tag(Shape2);
    zoxd_tag(Shape2Union);
    zoxd_nf_link(Shape2InputLink);
    zoxd_nf_links(Shape2MemberLinks);
    zoxd_tag(Shape2Circle);
    zoxd_tag(Shape2Triangle);
    zoxd_float2(Shape2Position);
    zoxd_float2(Shape2Size);
    zoxd_float2(Shape2Scale);
    zoxd_float(Shape2Radius);
}
