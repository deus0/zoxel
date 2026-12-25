zox_tag(SettingSeeThroughPortals);
zox_tag(Portal);            // a doorway on a surface: its Rotation3D's +z out of it, +y up it, Size2 its width and height
zox_tag(PortalLink);        // portal -> the portal it leads to, both ways (portals_link); none, it's shut
zoxc_float(PortalOpened);    // how much of its size it's drawn, 0 to 1 (portal_open_in, portal_close): its looks only
zoxc_double(PortalAttached); // it goes when the blocks behind it do (sys/surface.c): when it last looked, the engine's time
// on a body by a portal
zoxc_float3(PortalPoint);   // where the point of it that goes through was a frame ago (portal_body_point)
zox_tag(PortalExit);        // body -> the portal it's still coming out of
zox_tag(PortalTraversed);   // event: it's just gone through (gone again after its observers)
// on a portal's view, the camera past its other portal (sys/views.c)
zox_tag(PortalView);        // view -> the portal it's shown on, gone with it
zox_tag(PortalViewer);      // view -> the camera it's shown to, gone with it
zoxc_double(PortalSeen);    // when it was last wanted, the engine's time
typedef struct {
    float4x4 matrix;        // the view projection it was last drawn with, onto its part of the texture
    float4 depth_plane;     // its depth to metres (float4x4_depth_plane), for its outlines
    float2 across;          // how much of the texture's width it has, from and to
    float focal;            // the pixels a metre spans at a metre
} portal_eye_picture;
typedef struct {
    portal_eye_picture eyes[2];     // a headset's two, side by side (camera_eye_viewport), else the first
    int2 size;              // what its texture was made for: made again when any of these isn't what it has now
    guint texture, fbo;
    byte hdr;
    byte age;               // frames since it was drawn, up to portal_view_rate
    byte drawn;             // it has a picture
} PortalPicture;
zoxc_custom(PortalPicture);

void zox_components_portals(ecs* world) {
    zoxd_tag(SettingSeeThroughPortals);
    zoxd_tag(Portal);
    zoxd_nf_link(PortalLink);
    // a portal in a saved tree (a caster's, skills/portals) keeps its size, its colour and where it leads
    zox_add(zox_id(PortalLink), Saved);
    zox_add(zox_id(PortalLink), SavedLink);
    zox_add(zox_id(Size2), Saved);
    zox_add(zox_id(Color), Saved);
    zoxd_float(PortalOpened);
    zoxd_double(PortalAttached);
    zoxd_float3(PortalPoint);
    zoxd_nf_link(PortalExit);
    zoxd_nf_tag(PortalTraversed);
    zoxd_nf_link_owned(PortalView);
    zoxd_nf_link_owned(PortalViewer);
    zoxd_double(PortalSeen);
    zoxd(PortalPicture);
    zoxd(MaterialPortal);
}
