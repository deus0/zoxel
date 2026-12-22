zox_tag(Setting);
zox_tag(SetSetting);
zox_tag(ToggleSetting);
// its type, a tag each: a toggle (a byte on or off), a slider of a byte or a float in its bounds
zox_tag(SettingToggle);
zox_tag(SettingByteSlider);
zox_tag(SettingFloatSlider);
// the options menu's tab a setting shows on (huds/ins/settings.c), one each
zox_tag(SettingTabVideo);
zox_tag(SettingTabSound);
zox_tag(SettingTabInputs);
zox_tag(SettingTabWorld);
zox_tag(SettingTabGame);
zox_tag(SettingTabDebug);
zox_tag(SettingGizmo);
// can't be used here (i.e. a backend without it): the options menu shows it greyed, not toggled, a tooltip says why
zox_tag(SettingUnsupported);
zoxc_byte(SettingBit);
zoxc_byte(SettingByte);
zoxc_byte2(SettingByteBounds);
zoxc_int(SettingInt);
zoxc_float(SettingFloat);
zoxc_float2(SettingFloatBounds);
// its value as spawned (the game's and platform's defaults, before the settings file loads): Reset sets it back
zoxc_float(SettingDefault);
zox_tag(SettingLink);
zox_tag(SettingPrefabLink);
// shown under another, a toggle (its group): the options menu lists it in the toggle's group, shown while it's on
zox_tag(SettingGroupLink);
zoxc_byte(LoadSettings);
#define zox_load_settings_start 1
#define zox_load_settings_spawn 2
#define zox_load_settings_run 3
#define zox_load_settings_end 0

void zox_components_settings(ecs* world) {
    zoxd_tag(Setting);
    zoxd_nf_tag(SetSetting);
    zoxd_nf_tag(ToggleSetting);
    zoxd_tag(SettingToggle);
    zoxd_tag(SettingByteSlider);
    zoxd_tag(SettingFloatSlider);
    zoxd_tag(SettingTabVideo);
    zoxd_tag(SettingTabSound);
    zoxd_tag(SettingTabInputs);
    zoxd_tag(SettingTabWorld);
    zoxd_tag(SettingTabGame);
    zoxd_tag(SettingTabDebug);
    zoxd_nf_tag(SettingGizmo);
    zoxd_tag(SettingUnsupported);
    zoxd_byte(SettingBit);
    zoxd_byte(SettingByte);
    zoxd_byte2(SettingByteBounds);
    zoxd_int(SettingInt);
    zoxd_float(SettingFloat);
    zoxd_float2(SettingFloatBounds);
    zoxd_float(SettingDefault);
    zoxd_nf_link(SettingLink);
    zoxd_nf_link(SettingPrefabLink);
    zoxd_nf_link(SettingGroupLink);
    zoxd_byte(LoadSettings);
}
