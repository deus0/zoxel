zox_tag(Camera);
zox_tag(CameraLink);
zox_tag(Camera2);
zox_tag(Camera3);
zox_tag(Underwater);        // a 3D camera inside water (src/terrains/voxel/sys/water_view.c): blue fog, muffled sounds
zox_tag(CameraUI);
zox_tag(XrCamera);          // renders per eye (xr: a headset or the simulator), not as a screen camera
zox_tag(Perspective);
zox_tag(Orthographic);
zoxc_byte(CameraState);
zoxc_byte(CameraViewing);
zoxc_float(FieldOfView);
zoxc_float4(FieldOfViewAngles);   // radians left, right, down, up: projected from these, not FieldOfView and the aspect (XR's eyes)
zoxc_float(CameraNearDistance);
zoxc_float(CameraFarDistance);
zox_tag(CameraTarget);     // camera -> the entity it follows
zox_tag(CameraFollowLink);
zoxc_int2(ScreenPosition);
zoxc_float4(ScreenToCanvas);
zoxc(ProjectionMatrix, float4x4);
zoxc(ViewProjectionMatrix, float4x4); // todo: rename to ViewProjectionMatrix
#define zox_camera_planes 6
zoxc_array(CameraPlanes, plane, zox_camera_planes);
zoxc_array(FrustumCorners, double3, 8);
// Filters
zox_tag(CameraFilter);
zox_tag(CameraRenderer);   // entity -> the only camera allowed to render it
zox_tag(ViewportCamera);
// Render Cameras
zox_tag(RenderCamera);
zox_tag(CameraViewport);     // an extra view in its part of the screen (spawn_viewport_camera): its own screen texture
zox_tag(CameraEarly);        // a render camera drawn before the others: they show its texture in the world (a portal's view)
zoxc_byte(CameraEarlyOrder);   // an early one before those of a lower order: they show its texture (0 without it)
zox_tag(CameraIdle);         // not drawn now
zoxc_float4(CameraClip);     // a plane in the world (xyz its normal, w): only what's on its side is drawn, zero for none
zoxc(CameraCarry, float4x4); // a CameraEarly seen by a headset's eyes, a picture each: from where they are to where it sees for them (a portal's way through)
zox_tag(RenderTextureLink);    // camera -> the render texture it draws to
zoxc_float3(SkyTint);       // the light of its realm's sky on it: its suns summed, a night floor (sky/sys/camera_sky.c)
zoxc_float3(SunDirection);  // towards its realm's brightest sun, normalized
zoxc_float3(SunColor);      // that sun's colour now: its realm's sunset colour low down, its own high up
zoxc_float(OrbitDistance);  // an orbit camera's distance from its CameraTarget, metres (controllers3/sys/orbit.c)
zoxc_float(OrbitIdle);      // seconds since its last manual look; follow-behind resumes after a delay
// Properties
zox_tag(CanRoam);
zox_tag(Roaming);
zox_tag(AttachDirty);

void zox_components_cameras(ecs *world) {
    zoxd_float3(SkyTint);
    zoxd_float3(SunDirection);
    zoxd_float3(SunColor);
    zoxd_tag(Camera);
    zoxd_tag(XrCamera);
    zoxd_nf_link(CameraLink);
    zoxd_tag(Camera2);
    zoxd_tag(Camera3);
    zoxd_tag(Underwater);
    zoxd_tag(CameraUI);
    zoxd_tag(ViewportCamera);
    zoxd_tag(Perspective);
    zoxd_tag(Orthographic);
    zoxd_byte(CameraState);
    zoxd_byte(CameraViewing);
    zoxd_float(FieldOfView);
    zoxd_float4(FieldOfViewAngles);
    zoxd_float(CameraNearDistance);
    zoxd_float(CameraFarDistance);
    zoxd_int2(ScreenPosition);
    zoxd_nf_link(CameraTarget);
    zoxd_nf_link(CameraFollowLink);
    zoxd(ProjectionMatrix);
    zoxd(ViewProjectionMatrix);
    // zoxd(ViewProjectionMatrix)
    zoxd_float4(ScreenToCanvas);
    zox_define_component_array(FrustumCorners);
    zox_define_component_array(CameraPlanes);
    // render cameras
    zoxd_tag(RenderCamera);
    zoxd_tag(CameraViewport);
    zoxd_nf_link(RenderTextureLink);
    zoxd_float(OrbitDistance);
    zoxd_float(OrbitIdle);
    // Filters
    zoxd_tag(CameraEarly);
    zoxd_byte(CameraEarlyOrder);
    zoxd_tag(CameraIdle);
    zoxd_float4(CameraClip);
    zoxd(CameraCarry);
    zoxd_tag(CameraFilter);
    zoxd_nf_link(CameraRenderer);
    // temp properties
    zoxd_nf_tag(CanRoam);
    zoxd_tag(Roaming);
    zoxd_nf_tag(AttachDirty);
}
