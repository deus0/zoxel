#include "font_texture.c"
#include "load.c"

void zox_systems_zigels(ecs* world) {
    zox_system(
        font_file_load_system,
        zoxp_files,
        [in] saves.FolderPath,
        [none] glyphs.FontFile,
        [none] saves.Loading,
    );
    zox_filter(
        fonts,
        [none] FontTexture,
        [out] textures.GenerateTexture
    );
    zox_system_ctx(
        font_texture_system,
        zoxp_update,
        fonts,
        [in] GlyphIndex,
        [in] textures.FillColor,
        [in] textures.OutlineColor,
        [in] rendering.TextureSize,
        [in] glyphs.FontThickness,
        [in] textures.OutlineThickness,
        [out] textures.GenerateTexture,
        [out] textures.TextureData,
        [none] FontTexture,
    );
}
