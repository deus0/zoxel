// XR controllers (fun/controller.c): a device a hand
#define xr_hand_left 0
#define xr_hand_right 1
#define xr_trigger_cutoff 0.75f
zox_tag(XrController);
zoxc_byte(XrHand);
// a hand's fingers curled, 0 open to 1 closed: thumb, index, middle, ring and pinky (a controller's touch sensors,
//  trigger and grip: fun/runtime.c xr_controllers_system, the runtime's fingers)
zoxc_float4(XrFingers);
// the xr camera's culling angles (FieldOfViewAngles) before its eyes are known, wide (fun/cull.c)
#define xr_cull_angles_default (float4) { -1.0f, 1.0f, -1.0f, 1.0f }
byte xr_recentred = 0;      // the tracking space was recentred (a headset's event, openxr/frames.c): the body takes it up

// its settings, each its own tag (a setting's observer finds it by it, not its name)
zox_tag(SettingXRHeight);
zox_tag(SettingXRStickSelect);
