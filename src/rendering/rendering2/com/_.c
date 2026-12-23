zox_tag(BasicMesh2);
zox_tag(TexturedMesh2);
zoxc_guint(MaterialBlur);
zoxc_guint(MaterialVignette);
zoxc_guint(MaterialTint);
zoxc_guint(MaterialLids);
#include "matrix.c"
#include "textured.c"
zoxc_byte(FlipX);     // its picture is drawn the other way round, left to right

void zox_components_basics2(ecs* world) {
    zoxd_tag(BasicMesh2);
    zoxd_tag(TexturedMesh2);
    zoxd_guint(MaterialBlur);
    zoxd_guint(MaterialVignette);
    zoxd_guint(MaterialTint);
    zoxd_guint(MaterialLids);
    zoxd(MaterialTextured2D);
    zoxd_byte(FlipX);
    zoxd(attributes_matrixui);
}
