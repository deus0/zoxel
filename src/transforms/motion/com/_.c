zox_tag(FollowTargetLink);    // this entity follows the target's pose
zoxc_float3(FollowOffset);    // its offset in the target's frame
zoxc_float3(UITrail);         // extra target-local height for a 3D label
zox_tag(ElementBillboard);    // rotate a 3D element towards its closest camera
zox_tag(Viewpoint);           // a pose that billboards can face, inherited by camera prefabs

void zox_components_motion(ecs* world) {
    zoxd_nf_link(FollowTargetLink);
    zoxd_float3(FollowOffset);
    zoxd_float3(UITrail);
    zoxd_tag(ElementBillboard);
    zoxd_tag(Viewpoint);
}
