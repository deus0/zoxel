zox_tag(Portal);            // a doorway on a surface: its Rotation3D's +z out of it, +y up it, Size2 its width and height
zox_tag(PortalLink);        // portal -> the portal it leads to, both ways (portals_link); none, it's shut

void zox_components_portals(ecs* world) {
    zoxd_tag(Portal);
    zoxd_nf_link(PortalLink);
}
