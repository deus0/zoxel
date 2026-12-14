#include "load.c"
#include "glyph_map.c"

void zox_systems_zigels(ecs* world) {
    zox_system(
        font_file_load_system,
        zoxp_files,
        [in] saves.FolderPath,
        [none] glyphs.FontFile,
        [none] saves.Loading,
    );
    zox_system(
        glyph_map_draw_system,
        zoxp_update,
        [in] rendering.TextureSize,
        [in] glyphs.FontThickness,
        [in] textures.OutlineThickness,
        [out] textures.TextureData,
        [none] glyphs.GlyphMap,
        [none] glyphs.GenerateGlyphMap,
    );
}
