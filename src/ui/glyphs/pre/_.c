entity prefab_zigel;
entity zox_font_style_monocraft;
entity prefab_font_style;
entity prefab_font;
entity zox_font_style_default;

entity get_font_style_using() {
    if (zox_font_style_monocraft) {
        return zox_font_style_monocraft;
    }
    return zox_font_style_default;
}

#include "graph.c"
#include "font.c"
#include "font_style.c"
#include "glyph.c"
#include "ttf.c"
#include "glyph_map.c"

int get_zigels_count(ecs *world) {
    return zox_count_types(Glyph);
}

void zox_spawn_prefabs_zigels(ecs *world) {
    prefab_font = spawn_font_prefab(world);
    prefab_font_style = spawn_prefab_font_style(
        world,
        prefab_font);
    glyph_graph = spawn_glyph_graph(world);
    prefab_zigel = spawn_prefab_glyph(
        world,
        prefab_element);
    // no MaskBackdrop: glyphs always on a transparent background, 2D and 3D (doc/modules/uis.md Glyph maps; a Quest
    //  play test: every 3D ui had boxes behind its texts, a name label's white outline a white box)
    prefab_glyph_map = spawn_prefab_glyph_map(world);
}
