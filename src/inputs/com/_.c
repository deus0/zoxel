zox_tag(Device);
zox_tag(Zevice);
zox_tag(Gamepad);
zox_tag(DeviceLost);     // a player's gamepad was unplugged, until another reaches it (huds: the disconnect screen)
zox_tag(KeyDown);
zox_tag(KeyUp);
zox_tag(Touchscreen);
zox_tag(Mouse);
zox_tag(Finger);
zoxc_ulong(TouchFingerID);
zox_tag(TouchLookBlocked);   // this touch began on UI; it doesn't turn the camera until release
zox_tag(ZeviceBumper);
zox_tag(MousePointer);
zox_tag(DeviceNavigator);
zox_tag(SettingTouchLookJoystick);
zox_tag(RightHand);   // a tracked right hand, with Position3D for 3D huds
// fills another device (the XR simulator's keyboard and mouse fill its controller): never a device mode of its
//  own, never disabled by one
zox_tag(DeviceFeeder);
// zoxc_byte(DeviceDisabled);
// zoxc_byte(ZeviceDisabled);
zoxc_byte(ZeviceButton);
zoxc_byte(ZevicePointer);
zoxc_byte(ZevicePointerOld);
zoxc_byte(ZevicePointerRight);
zoxc_byte(DeviceButtonType);
zoxc_byte(RealButtonIndex);
zoxc_byte(DeviceLayout);
zoxc_byte(MouseLock);
zox_tag(MouseLockOnFocus);  // locked when focus was lost; restore that lock on focus gained
zoxc_byte(DeviceMode);
zoxc_byte(LastDeviceMode);
zoxc_byte(DeviceModeDirty);
zoxc_byte(DeviceHasInput);
zoxc_float2(ZeviceStick);
zoxc_int2(ZevicePointerPosition);
zoxc_int2(ZevicePointerDelta);
zoxc_int2(ZeviceWheel);
zox_tag(DeviceLink);       // links to a device, i.e. from its zevices
zox_tag(ZeviceLink);       // links to a zevice, i.e. a pointer
zox_tag(VirtualZeviceLink);
zox_tag(GamepadLink);      // a player's gamepad, the one it switched to gamepad with (more can join as players)
#include "keyboard.c"
#include "actions.c"

void zox_components_inputs(ecs *world) {
    zoxd_tag(Device);
    zoxd_tag(Zevice);
    zoxd_tag(Gamepad);
    zoxd_tag(Touchscreen);
    zoxd_tag(Finger);
    zoxd_ulong(TouchFingerID);
    zoxd_tag(TouchLookBlocked);
    zoxd_tag(Mouse);
    zoxd_tag(ZeviceBumper);
    zoxd_tag(MousePointer);
    zoxd_tag(DeviceNavigator);
    zoxd_tag(SettingTouchLookJoystick);
    zoxd_tag(RightHand);
    zoxd_tag(DeviceFeeder);
    zoxd_tag(DeviceLost);
    zoxd_nf_tag(KeyDown);
    zoxd_nf_tag(KeyUp);
    zoxd_tag(Keyboard);
    // zoxd_byte(DeviceDisabled);
    // zoxd_byte(ZeviceDisabled);
    zoxd_byte(ZevicePointer);
    zoxd_byte(ZevicePointerOld);
    zoxd_byte(ZevicePointerRight);
    zoxd_byte(ZeviceButton);
    zoxd_byte(DeviceButtonType);
    zoxd_byte(RealButtonIndex);
    zoxd_byte(DeviceLayout);
    zoxd_byte(MouseLock);
    zoxd_tag(MouseLockOnFocus);
    zoxd_byte(DeviceMode);
    zoxd_byte(LastDeviceMode);
    zoxd_byte(DeviceModeDirty);
    zoxd_byte(DeviceHasInput);
    zoxd_int2(ZevicePointerPosition);
    zoxd_int2(ZevicePointerDelta);
    zoxd_int2(ZeviceWheel);
    zoxd_float2(ZeviceStick);
    zoxd_nf_link(DeviceLink);
    zoxd_nf_link(ZeviceLink);
    zoxd_nf_link(VirtualZeviceLink);
    zoxd_nf_link(GamepadLink);
    zox_components_input_actions(world);
}
