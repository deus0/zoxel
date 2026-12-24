
// globals for now...
byte grayscale_mode = 0;
color viewport_clear_color = { 0, 0, 0, 255 };
zoxc_color(Color);
zoxc_color(SecondaryColor);
zoxc_color(TertiaryColor);        // a third, its second's partner (a triad)
zoxc_color_rgb(ColorRGB);
zoxc_color_rgb(SecondaryColorRGB);
zoxc_color_rgb(FogColor);
zoxc_arrayd(Colors, color)
zoxc_arrayd(ColorRGBs, color_rgb)
zoxc_arrayd(ColorGlows, byte)    // a palette colour's glow (ColorRGBs' index), 0 none; shorter or empty: none
// colour themes (ins/color.c): an owner's (a realm's) theme, a child, its colours its children, each a harmony, a
//  lightness and a chroma tag; art finds a colour by its tags, made from the theme's seed
zox_tag(ColorTheme);
zox_tag(GenerateTheme);         // a realm's theme to make: its work
zox_tag(ColorEntity);
zoxc_float3(ColorLCH);          // its OKLCH: lightness 0 to 1, chroma 0 to ~0.37, hue degrees (fun/oklch.c)
zoxc_float(ColorTemperature);   // -1 cool, 1 warm, 0 grey: to pick by
// a colour's relations in its theme (linked as made): its shade and highlight, its other chroma, its base's
zox_tag(ColorDarkerLink);       // the same harmony and chroma, a lightness down (none from dark)
zox_tag(ColorLighterLink);      // a lightness up (none from light)
zox_tag(ColorChromaLink);       // its muted or vivid twin
zox_tag(ColorBaseLink);         // the base's of its lightness and chroma (a base's itself)
zox_tag(ColorMatchLinks);       // the colours it goes with: vivid, across the wheel, another lightness (link_theme_matches)
// harmony: its hue from the theme's base hue
zox_tag(ColorBase);
zox_tag(ColorAnalogous);        // near it (30)
zox_tag(ColorComplement);       // across (180)
zox_tag(ColorSplit);            // either side of across (150, 210)
zox_tag(ColorTriadic);          // a third round (120, 240)
zox_tag(ColorNeutral);          // almost grey, its base's hue a tint
// lightness: dark leans cool, light warm (hue shifted, as painters' ramps)
zox_tag(ColorDark);
zox_tag(ColorMid);
zox_tag(ColorLight);
// chroma
zox_tag(ColorMuted);
zox_tag(ColorVivid);
#include "fun/_.c"
#include "dat/_.c"
#include "ins/color.c"
#include "sys/_.c"
#include "dbg/_.c"
#ifdef zox_tests
#include "tst/oklch.c"
#include "tst/themes.c"
#include "tst/linear.c"
#include "tst/hues.c"
#include "tst/hsv.c"
#include "tst/merge.c"
#endif

void spawn_prefabs_colors(ecs* world) {
    prefab_color_theme = spawn_prefab_color_theme(world);
    prefab_color = spawn_prefab_color(world);
    if (prefab_realm) {
        zox_add(prefab_realm, Colors);
    }
}

void import_colorz(ecs* world) {
    zox_module(colorz);
    zoxd_color(Color);
    zoxd_color(SecondaryColor);
    zoxd_color(TertiaryColor);
    zoxd_color_rgb(ColorRGB);
    zoxd_color_rgb(SecondaryColorRGB);
    zoxd_color_rgb(FogColor);
    zoxd_arrayd(ColorRGBs);
    zoxd_arrayd(ColorGlows);
    zoxd_arrayd(Colors);
    zoxd_tag(ColorTheme);
    zoxd_tag_event(GenerateTheme);
    zoxd_tag(ColorEntity);
    zoxd_float3(ColorLCH);
    zoxd_float(ColorTemperature);
    zoxd_nf_link(ColorDarkerLink);
    zoxd_nf_link(ColorLighterLink);
    zoxd_nf_link(ColorChromaLink);
    zoxd_nf_link(ColorBaseLink);
    zoxd_nf_links(ColorMatchLinks);
    zoxd_tag(ColorBase);
    zoxd_tag(ColorAnalogous);
    zoxd_tag(ColorComplement);
    zoxd_tag(ColorSplit);
    zoxd_tag(ColorTriadic);
    zoxd_tag(ColorNeutral);
    zoxd_tag(ColorDark);
    zoxd_tag(ColorMid);
    zoxd_tag(ColorLight);
    zoxd_tag(ColorMuted);
    zoxd_tag(ColorVivid);
    zox_systems_colors(world);
    spawn_prefabs_colors(world);
    spawn_themes_view(world);
#ifdef zox_tests
    zox_tsts_colors(world);
    zox_tsts_colors_merge(world);
#endif
}
