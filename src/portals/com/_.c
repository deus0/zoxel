zox_tag(Portal);            // a doorway on a surface: its Rotation3D's +z out of it, +y up it, Size2 its width and height
zox_tag(PortalLink);        // portal -> the portal it leads to, both ways (portals_link); none, it's shut
// on a body by a portal
zoxc_float3(PortalPoint);   // where the point of it that goes through was a frame ago (portal_body_point)
zox_tag(PortalExit);        // body -> the portal it's still coming out of
zox_tag(PortalTraversed);   // event: it's just gone through (gone again after its observers)

void zox_components_portals(ecs* world) {
    zoxd_tag(Portal);
    zoxd_nf_link(PortalLink);
    zoxd_float3(PortalPoint);
    zoxd_nf_link(PortalExit);
    zoxd_nf_tag(PortalTraversed);
}
