// a realm's colour theme (src/colors/ins/color.c), made first (GenerateTheme), before biomes and blocks read it; what each
//  material is in it (its harmony, lightness and chroma tags): game data, the colours the realm's own
//  - soil the base, grass across from it, sand near it and light, stone and mortar near grey, petals and ores a third
//    round: every realm its own hues, the same relations
typedef struct {
    entity* harmony;
    entity* lightness;
    entity* chroma;
} theme_pick;

#define theme_pick_soil { &zox_id(ColorBase), &zox_id(ColorMid), &zox_id(ColorMuted) }
#define theme_pick_grass { &zox_id(ColorComplement), &zox_id(ColorMid), &zox_id(ColorVivid) }
#define theme_pick_sand { &zox_id(ColorAnalogous), &zox_id(ColorLight), &zox_id(ColorMuted) }
#define theme_pick_snow { &zox_id(ColorNeutral), &zox_id(ColorLight), &zox_id(ColorMuted) }   // near white, the base's hue a tint
#define theme_pick_gravel { &zox_id(ColorNeutral), &zox_id(ColorMid), &zox_id(ColorMuted) }   // grey-brown, the base's hue a tint
#define theme_pick_clay { &zox_id(ColorAnalogous), &zox_id(ColorMid), &zox_id(ColorMuted) }   // reddish-brown, the base's hue close: no warm tag, Analogous keeps the base's family
#define theme_pick_sandstone { &zox_id(ColorAnalogous), &zox_id(ColorLight), &zox_id(ColorMuted) }   // pale warm yellow, the base's hue close: Analogous keeps the base's family, Light and Muted
#define theme_pick_basalt { &zox_id(ColorNeutral), &zox_id(ColorDark), &zox_id(ColorMuted) }   // near-black grey: Neutral, Dark, Muted
#define theme_pick_peat { &zox_id(ColorBase), &zox_id(ColorDark), &zox_id(ColorMuted) }   // very dark brown, the base's hue: Base, Dark, Muted
#define theme_pick_limestone { &zox_id(ColorNeutral), &zox_id(ColorLight), &zox_id(ColorMuted) }   // pale cream grey: Neutral, Light, Muted
#define theme_pick_slate { &zox_id(ColorComplement), &zox_id(ColorDark), &zox_id(ColorMuted) }   // dark blue grey: Complement, Dark, Muted
#define theme_pick_granite { &zox_id(ColorComplement), &zox_id(ColorLight), &zox_id(ColorMuted) }   // pale cool grey, slate's hue lighter: Complement, Light, Muted
#define theme_pick_loam { &zox_id(ColorBase), &zox_id(ColorMid), &zox_id(ColorMuted) }   // mid brown, the base's hue: Base, Mid, Muted
#define theme_pick_mud { &zox_id(ColorAnalogous), &zox_id(ColorDark), &zox_id(ColorMuted) }   // dark wet brown, near the base's hue: Analogous keeps the base's family, Dark and Muted
#define theme_pick_red_sand { &zox_id(ColorTriadic), &zox_id(ColorMid), &zox_id(ColorMuted) }   // warm red-orange: Triadic puts it a third round the wheel, Mid and Muted
#define theme_pick_stone { &zox_id(ColorNeutral), &zox_id(ColorMid), &zox_id(ColorMuted) }
#define theme_pick_obsidian { &zox_id(ColorNeutral), &zox_id(ColorDark), &zox_id(ColorMuted) }
#define theme_pick_wood { &zox_id(ColorBase), &zox_id(ColorMid), &zox_id(ColorVivid) }
#define theme_pick_brick { &zox_id(ColorBase), &zox_id(ColorMid), &zox_id(ColorVivid) }
#define theme_pick_mortar { &zox_id(ColorNeutral), &zox_id(ColorDark), &zox_id(ColorVivid) }
#define theme_pick_road { &zox_id(ColorNeutral), &zox_id(ColorMid), &zox_id(ColorVivid) }
#define theme_pick_plant { &zox_id(ColorComplement), &zox_id(ColorDark), &zox_id(ColorVivid) }
#define theme_pick_petal { &zox_id(ColorTriadic), &zox_id(ColorLight), &zox_id(ColorVivid) }
#define theme_pick_metal { &zox_id(ColorSplit), &zox_id(ColorDark), &zox_id(ColorMuted) }
#define theme_pick_water { &zox_id(ColorSplit), &zox_id(ColorMid), &zox_id(ColorVivid) }
#define theme_pick_oil { &zox_id(ColorAnalogous), &zox_id(ColorDark), &zox_id(ColorMuted) }
#define theme_pick_glow { &zox_id(ColorAnalogous), &zox_id(ColorLight), &zox_id(ColorVivid) }
#define theme_pick_magic { &zox_id(ColorTriadic), &zox_id(ColorMid), &zox_id(ColorVivid) }
#define theme_pick_ore { &zox_id(ColorSplit), &zox_id(ColorLight), &zox_id(ColorVivid) }
// furniture's (block graphs' inputs, blocks/fun/home.c block_pick): steel lighter than metal, cloth pale, books vivid
#define theme_pick_steel { &zox_id(ColorSplit), &zox_id(ColorLight), &zox_id(ColorMuted) }    // a blade, an anvil's face: metal's hue
#define theme_pick_gold { &zox_id(ColorAnalogous), &zox_id(ColorMid), &zox_id(ColorVivid) }
#define theme_pick_glass { &zox_id(ColorSplit), &zox_id(ColorLight), &zox_id(ColorMuted) }
#define theme_pick_linen { &zox_id(ColorNeutral), &zox_id(ColorLight), &zox_id(ColorMuted) }   // a sheet
#define theme_pick_cotton { &zox_id(ColorBase), &zox_id(ColorLight), &zox_id(ColorMuted) }    // a pillow
#define theme_pick_cut_wood { &zox_id(ColorBase), &zox_id(ColorLight), &zox_id(ColorMuted) }  // a log's end: wood's hue, pale
#define theme_pick_wax { &zox_id(ColorAnalogous), &zox_id(ColorLight), &zox_id(ColorMuted) }  // a hive's boxes
#define theme_pick_shadow { &zox_id(ColorNeutral), &zox_id(ColorDark), &zox_id(ColorMuted) }  // a hole's dark
#define theme_pick_bone { &zox_id(ColorAnalogous), &zox_id(ColorLight), &zox_id(ColorMuted) }  // old and pale
#define theme_pick_cloth { &zox_id(ColorComplement), &zox_id(ColorMid), &zox_id(ColorVivid) } // books' covers: three
#define theme_pick_leather { &zox_id(ColorAnalogous), &zox_id(ColorDark), &zox_id(ColorVivid) }
#define theme_pick_dye { &zox_id(ColorTriadic), &zox_id(ColorMid), &zox_id(ColorVivid) }
// stats: each its own place round the realm's wheel, vivid (bars, icons, potions)
#define theme_pick_health { &zox_id(ColorComplement), &zox_id(ColorMid), &zox_id(ColorVivid) }
#define theme_pick_energy { &zox_id(ColorAnalogous), &zox_id(ColorLight), &zox_id(ColorVivid) }
#define theme_pick_mana { &zox_id(ColorSplit), &zox_id(ColorMid), &zox_id(ColorVivid) }
#define theme_pick_soul { &zox_id(ColorTriadic), &zox_id(ColorDark), &zox_id(ColorVivid) }
#define theme_pick_sky { &zox_id(ColorSplit), &zox_id(ColorLight), &zox_id(ColorMuted) }
#define theme_pick_ghost { &zox_id(ColorTriadic), &zox_id(ColorLight), &zox_id(ColorMuted) }   // a ghost's streams

// the same by name, for what a file says (block color=wood: res/graphs), a pick an entity
void spawn_zoxel_color_picks(ecs* world) {
    const struct { const char* name; theme_pick pick; } picks[] = {
        { "soil", theme_pick_soil }, { "grass", theme_pick_grass }, { "sand", theme_pick_sand },
        { "snow", theme_pick_snow }, { "gravel", theme_pick_gravel }, { "clay", theme_pick_clay },
        { "sandstone", theme_pick_sandstone }, { "basalt", theme_pick_basalt }, { "peat", theme_pick_peat },
        { "limestone", theme_pick_limestone }, { "slate", theme_pick_slate }, { "granite", theme_pick_granite },
        { "loam", theme_pick_loam }, { "mud", theme_pick_mud }, { "red_sand", theme_pick_red_sand },
        { "stone", theme_pick_stone }, { "obsidian", theme_pick_obsidian }, { "wood", theme_pick_wood },
        { "brick", theme_pick_brick }, { "mortar", theme_pick_mortar }, { "road", theme_pick_road },
        { "plant", theme_pick_plant }, { "petal", theme_pick_petal }, { "metal", theme_pick_metal },
        { "water", theme_pick_water }, { "oil", theme_pick_oil }, { "glow", theme_pick_glow },
        { "magic", theme_pick_magic }, { "ore", theme_pick_ore }, { "steel", theme_pick_steel },
        { "gold", theme_pick_gold }, { "glass", theme_pick_glass }, { "linen", theme_pick_linen },
        { "cotton", theme_pick_cotton }, { "cut_wood", theme_pick_cut_wood }, { "wax", theme_pick_wax },
        { "shadow", theme_pick_shadow }, { "bone", theme_pick_bone }, { "cloth", theme_pick_cloth },
        { "leather", theme_pick_leather }, { "dye", theme_pick_dye }, { "health", theme_pick_health },
        { "energy", theme_pick_energy }, { "mana", theme_pick_mana }, { "soul", theme_pick_soul },
        { "sky", theme_pick_sky }, { "ghost", theme_pick_ghost },
    };
    for (size_t i = 0; i < sizeof(picks) / sizeof(*picks); i++) {
        spawn_color_pick(world, picks[i].name, *picks[i].pick.harmony, *picks[i].pick.lightness, *picks[i].pick.chroma);
    }
}

// the realm's colour for a material (theme_pick_soil..), white if it has no theme (or the game's, its owner)
static inline color realm_color(ecs* world, entity realm, const theme_pick pick) {
    return find_color(world, realm, *pick.harmony, *pick.lightness, *pick.chroma, color_white);
}

// the realm's colour of a pick's lightness and chroma, any hue of its theme by the seed (find_seeded_color)
static inline color realm_seeded_color(ecs* world, entity realm, const theme_pick pick, lint seed, entity away, float vary) {
    return find_seeded_color(world, realm, *pick.lightness, *pick.chroma, seed, away, vary, color_white);
}

// the realm's coolest colour of a lightness and chroma (any harmony): ice's pale blue, whatever its base's hue
static inline color realm_cool_color(ecs* world, entity realm, entity lightness, entity chroma) {
    return find_coolest_color(world, realm, lightness, chroma, color_white);
}

// the ui's style picks from its theme (VR glass, doc/design/ui.md: dark panels three quarters opaque, thin light borders
//  in the base hue, a selection's border bright): an element style (its tag), its colour (FillColor..), the theme colour's tags, its alpha
void spawn_zoxel_style_picks(ecs* world) {
    const entity base = zox_id(ColorBase), analogous = zox_id(ColorAnalogous), complement = zox_id(ColorComplement),
        split = zox_id(ColorSplit), triadic = zox_id(ColorTriadic), neutral = zox_id(ColorNeutral);
    const entity dark = zox_id(ColorDark), mid = zox_id(ColorMid), light = zox_id(ColorLight);
    const entity muted = zox_id(ColorMuted), vivid = zox_id(ColorVivid);
    const entity fill = zox_id(FillColor), outline = zox_id(OutlineColor), font = zox_id(FontFillColor),
        font_outline = zox_id(FontOutlineColor), selected_fill = zox_id(SelectedFillColor),
        selected_outline = zox_id(SelectedOutlineColor), active = zox_id(ActiveColor);
    spawn_style_pick(world, zox_id(Window), fill, neutral, dark, muted, 191);
    spawn_style_pick(world, zox_id(Window), outline, base, light, muted, 230);
    spawn_style_pick(world, zox_id(Header), fill, base, dark, vivid, 191);
    spawn_style_pick(world, zox_id(Header), outline, base, light, muted, 230);
    spawn_style_pick(world, zox_id(Header), font, analogous, light, vivid, 172);
    spawn_style_pick(world, zox_id(Header), font_outline, complement, dark, vivid, 222);
    spawn_style_pick(world, zox_id(WindowFooter), fill, neutral, dark, vivid, 191);
    spawn_style_pick(world, zox_id(WindowFooter), outline, base, light, muted, 230);
    spawn_style_pick(world, zox_id(Button), fill, neutral, dark, muted, 66);
    spawn_style_pick(world, zox_id(Button), outline, base, light, muted, 150);
    spawn_style_pick(world, zox_id(Button), font, complement, light, vivid, 172);
    spawn_style_pick(world, zox_id(Button), font_outline, complement, dark, vivid, 222);
    spawn_style_pick(world, zox_id(Button), selected_fill, split, mid, muted, 66);
    spawn_style_pick(world, zox_id(Button), selected_outline, complement, light, vivid, 255);
    spawn_style_pick(world, zox_id(Button), active, analogous, light, vivid, 172);
    spawn_style_pick(world, zox_id(ButtonDisabled), fill, neutral, dark, vivid, 40);
    spawn_style_pick(world, zox_id(ButtonDisabled), font, neutral, mid, muted, 172);
    spawn_style_pick(world, zox_id(ButtonDisabled), outline, base, mid, muted, 66);
    spawn_style_pick(world, zox_id(ButtonDisabled), font_outline, complement, dark, vivid, 222);
    spawn_style_pick(world, zox_id(CloseButton), fill, neutral, dark, muted, 66);
    spawn_style_pick(world, zox_id(CloseButton), outline, base, mid, muted, 200);
    spawn_style_pick(world, zox_id(CloseButton), font, neutral, light, muted, 172);
    spawn_style_pick(world, zox_id(CloseButton), font_outline, neutral, mid, muted, 222);
    spawn_style_pick(world, zox_id(Frame), fill, neutral, dark, muted, 110);
    spawn_style_pick(world, zox_id(Frame), outline, neutral, mid, muted, 80);
    spawn_style_pick(world, zox_id(Frame), selected_fill, neutral, mid, vivid, 255);
    spawn_style_pick(world, zox_id(Frame), active, neutral, light, vivid, 255);
    // a slot's frame by what's in it: a dark well, its edge quiet, the picked action's the colour whole; and the pals' windows
    const struct { entity kind, harmony; } frames[] = { { zox_id(ItemFrame), analogous }, { zox_id(SkillFrame), complement },
        { zox_id(PalFrame), triadic }, { zox_id(StatFrame), split }, { zox_id(QuestFrame), base } };
    for (byte i = 0; i < 5; i++) {
        spawn_style_pick(world, frames[i].kind, fill, frames[i].harmony, dark, vivid, 130);
        spawn_style_pick(world, frames[i].kind, outline, frames[i].harmony, mid, vivid, 120);
        spawn_style_pick(world, frames[i].kind, selected_fill, frames[i].harmony, mid, vivid, 255);
        spawn_style_pick(world, frames[i].kind, active, frames[i].harmony, light, vivid, 255);
    }
    spawn_style_pick(world, zox_id(MenuPals), fill, neutral, dark, muted, 215);
    spawn_style_pick(world, zox_id(MenuPals), outline, triadic, mid, vivid, 255);
    spawn_style_pick(world, zox_id(ElementHandle), fill, neutral, mid, vivid, 66);
    spawn_style_pick(world, zox_id(ElementHandle), outline, neutral, mid, muted, 200);
    spawn_style_pick(world, zox_id(Tooltip), fill, neutral, dark, muted, 222);
    spawn_style_pick(world, zox_id(Tooltip), outline, neutral, dark, muted, 222);
    spawn_style_pick(world, zox_id(Tooltip), font, neutral, light, muted, 222);
    spawn_style_pick(world, zox_id(Tooltip), font_outline, complement, dark, vivid, 222);
    // map markers: villagers in the base's neighbour, monsters across the wheel (they stand out), critters plain
    spawn_style_pick(world, zox_id(MapMarkerVillager), fill, analogous, mid, vivid, 230);
    spawn_style_pick(world, zox_id(MapMarkerVillager), outline, analogous, dark, muted, 233);
    spawn_style_pick(world, zox_id(MapTownMarker), fill, analogous, light, muted, 240);
    spawn_style_pick(world, zox_id(MapTownMarker), outline, analogous, dark, muted, 233);
    spawn_style_pick(world, zox_id(MapDungeonMarker), fill, neutral, light, muted, 240);
    spawn_style_pick(world, zox_id(MapDungeonMarker), outline, complement, dark, muted, 233);
    spawn_style_pick(world, zox_id(MapMarkerMonster), fill, complement, mid, vivid, 240);
    spawn_style_pick(world, zox_id(MapMarkerMonster), outline, complement, dark, muted, 233);
    spawn_style_pick(world, zox_id(MapMarkerCritter), fill, neutral, light, muted, 220);
    spawn_style_pick(world, zox_id(MapMarkerCritter), outline, neutral, dark, muted, 233);
    spawn_style_pick(world, zox_id(Element), fill, neutral, dark, muted, 66);
    spawn_style_pick(world, zox_id(Element), outline, base, mid, muted, 200);
    spawn_style_pick(world, zox_id(IconOverlay), fill, triadic, mid, vivid, 144);
    spawn_style_pick(world, zox_id(IconOverlay), outline, neutral, dark, muted, 144);
    // the game log's kinds: their text
    const struct { entity kind, harmony; } logs[] = { { zox_id(GameLogCombat), complement }, { zox_id(GameLogItem), triadic },
        { zox_id(GameLogLevel), analogous }, { zox_id(GameLogQuest), base } };
    for (byte i = 0; i < 4; i++) {
        spawn_style_pick(world, logs[i].kind, font, logs[i].harmony, light, vivid, 230);
        spawn_style_pick(world, logs[i].kind, font_outline, neutral, dark, muted, 222);
    }
}

// the game's own theme (its menus, before a realm), a realm's replacing it as it's made
#define zoxel_theme_seed 3691
entity zoxel_theme_owner = 0;

void spawn_zoxel_theme(ecs* world) {
    zoxel_theme_owner = zox_new();
    zox_set_unique_name(zoxel_theme_owner, "zoxel_theme");
    spawn_color_theme(world, zoxel_theme_owner, zoxel_theme_seed);
    spawn_zoxel_style_picks(world);
    restyle_from_theme(world, zoxel_theme_owner);
}

// a realm's theme seed, from its seed
#define realm_theme_seed(seed) ((seed) + 7919)

// the new realm window shows its realm's look: a theme from the seed it shows (its Seed), the window's child (gone
//  with it), restyled by a frame later (once made, as a realm's is by realm_style_system); the main menu the
//  game's own again
void realm_preview_restyle(ecs* world, entity owner) {
    if (!zox_valid(owner)) {
        return;
    }
    restyle_from_theme(world, owner);
}

void realm_preview_theme_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Seed);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Seed, seed);
        spawn_color_theme(world, e, realm_theme_seed(seed->value));
        delay_event(world, &realm_preview_restyle, e, 0.01);
    }
}

void main_menu_theme_event(iter* it) {
    zox_sys_world();
    restyle_from_theme(world, zoxel_theme_owner);
}

void realm_colors_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    zox_sys_in(Seed);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        zox_sys_i(Seed, seed);
        generate_step_end(world, e, zox_id(GenerateTheme), counter);
        spawn_color_theme(world, e, realm_theme_seed(seed->value));
    }
    zox_sys_on_end();
} zoxd_system(realm_colors_spawn_system);

// a realm starts generating (core Generating): its theme is work to do
void realm_theme_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateTheme));
}

// the ui restyled from the realm's theme
void realm_style_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        generate_step_end(world, e, zox_id(GenerateStyle), counter);
        restyle_from_theme(world, e);
    }
    zox_sys_on_end();
} zoxd_system(realm_style_system);

// a realm starts generating (core Generating): the ui's style is work to do
void realm_style_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateStyle));
}
