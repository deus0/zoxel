enum {
    shape3_box,
    shape3_ellipsoid,
    shape3_cylinder,
    shape3_cone,
};

zox_tag(Shape3);
zox_tag(GenerateShapes);  // a realm's named shapes to make: its work
zox_tag(Shape3Union);
zox_tag(Shape3MemberLinks);
zox_tag(Shape3InputLink);
zox_tag(Shape3CutoutLink);
zoxc_float3(Shape3Translation);
typedef struct {
    float3 position, size;
    byte kind;
} Shape3Volume;
zoxc_custom(Shape3Volume);
zoxc_byte3(Shape3Position);
zoxc_byte3(Shape3Size);
zoxc_float3(Shape3Scale);

void zox_components_shapes3(ecs* world) {
    zoxd_tag(Shape3);
    zoxd_tag_event(GenerateShapes);
    zoxd_tag(Shape3Union);
    zoxd_nf_link(Shape3InputLink);
    zoxd_nf_links(Shape3MemberLinks);
    zoxd_nf_link(Shape3CutoutLink);
    zoxd_float3(Shape3Translation);
    zoxd(Shape3Volume);
    zoxd_byte3(Shape3Position);
    zoxd_byte3(Shape3Size);
    zoxd_float3(Shape3Scale);
}
