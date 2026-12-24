zox_tag(Skybox);
zox_tag(SkyBlendLink);
zox_tag(SkyBlendStart);
zoxc_dirty(SkyColors);      // its palette changed, then for a frame its program takes it (sky_colors_upload_system)
zox_tag(GameSky);
zoxc_float(SkyBlend);

typedef struct { color_rgb top, bottom; } SkyPalette;
typedef SkyPalette SkyColorFrom;
typedef SkyPalette SkyColorTarget;
typedef SkyPalette SkyMenuPalette;
typedef SkyPalette SkyGamePalette;
zoxc_custom(SkyColorFrom);
zoxc_custom(SkyColorTarget);
zoxc_custom(SkyMenuPalette);
zoxc_custom(SkyGamePalette);

typedef struct { gint top, bottom, daylight; } MaterialSky;
zoxc_custom(MaterialSky);

zox_tag(Cloud);
zoxc_float3(CloudCentre);    // on a realm: where its clouds wrap round (the listening camera), set once it has clouds
zox_tag(Sun);                // a light source in the sky, a child of its realm (pre/sun.c)
zox_tag(GenerateSuns);  // a realm's suns to make: its work
zoxc_float(DayLength);       // seconds of its day, by its realm's clock
zoxc_float(DayStart);        // its time of day as its realm's clock starts: 0 midnight, 0.5 noon

void zox_components_sky(ecs* world) {
    zoxd_nf_link(Skybox);
    zoxd_nf_link(SkyBlendLink);
    zoxd_nf_tag(SkyBlendStart);
    zoxd_dirty(SkyColors);
    zoxd_tag(GameSky);
    zoxd_float(SkyBlend);
    zoxd(SkyColorFrom);
    zoxd(SkyColorTarget);
    zoxd(SkyMenuPalette);
    zoxd(SkyGamePalette);
    zoxd(MaterialSky);
    zoxd_tag(Cloud);
    zoxd_float3(CloudCentre);
    zoxd_tag(Sun);
    zoxd_tag_event(GenerateSuns);
    zoxd_float(DayLength);
    zoxd_float(DayStart);
}
