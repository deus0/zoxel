// a portal's view: the camera past its other portal, for one camera looking at it (sys/views.c). Drawn before the rest
//  into its own texture (CameraEarly), which the portal shows that camera
entity spawn_prefab_portal_view(ecs* world) {
    zox_prefab_child(prefab_camera3);
    zox_prefab_name("portal_view");
    zox_add(e, CameraEarly);
    zox_setv(e, CameraEarlyOrder, 0);
    zox_add(e, CameraIdle);
    zox_add(e, RenderCamera);
    add_prefab_render_camera(world, e);
    zox_setv(e, TextureGPULink, 0);
    zox_setv(e, CameraClip, float4_zero);
    const PortalPicture picture = { 0 };
    zox_set_data(e, PortalPicture, picture);
    zox_setv(e, PortalSeen, 0);
    return e;
}
