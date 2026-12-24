zox_tag(Texture);
zox_tag(Tilemap);
zox_tag(Tilemap2); // one atlas origin per tile index
zox_tag(FixToLayout);   // snap texture to layout size
zox_tag(TextureDirty);
// types of textures
zox_tag(NoiseTexture);
zox_tag(DirtTexture);
zox_tag(GrassTexture);
zox_tag(SandTexture);
zox_tag(StoneTexture);
zox_tag(ObsidianTexture);
zox_tag(TextureRGB);
zox_tag(GenerateTilemap);    // a tilemap's pixels from its textures, then its uvs (GenerateTilemapUVs, blocks)
zox_tag(GenerateTilemapUVs);
zox_tag(GenerateVoxTexture); // a vox texture baked from its model's side (chunks3)
zoxc_byte(OutlineThickness);
zoxc_byte(FrameCorner);
zoxc_double(AnimateTexture);    // a time an animated texture last changed (cracks' last frame step)
// zoxc_uint(TilemapIndex);
zoxc_int2(TilemapSize);
zox_tag(TextureLink);
zox_tag(TextureGraph);       // a texture's graph (ins/graph.c): its processes' variables set from their texture (eve/_.c)
zox_tag(TextureGraphPreview);
// texture graphs' nodes (ins/graph.c): each draws on its "texture" input, out its "texture" output to the next
zox_tag(FillNode);           // its "color" over the whole texture, made its size
zox_tag(FillShape2Node);     // its "color" over its region: its "shape" (shapes2), "inset", "width", "corner"
zox_tag(GradientNode);        // its region shaded lighter at its top and darker at its bottom by its "gradient"
zox_tag(BevelNode);          // its region's first ring raised: "light", "dark"
zox_tag(NoiseNode);          // its region brightened by up to its "amount", by its "seed"
zox_tag(OutlineNode);        // its "fill" coloured shape's edge, "thickness" wide, its "color"; no "fill": round a model's picture
zox_tag(VaryNode);           // each pixel's channels varied up to its "amount" either side, by its "seed"
zox_tag(GlowNode);           // its "color" soft round the middle, its "radius" of the texture, its alpha its strength
zox_tag(ShadeNode);          // a model's picture lit by its depth (TextureDepth): "light", "dark", "rim" (gen/shade.c)
zox_tag(BorderNode);         // its region's border, "width" wide, its "color" over it by its alpha
zox_tag(WaterNode);          // ripple frames over its "color", by its "seed", animated (gen/water.c)
zox_tag(TextureOutputNode);  // a texture graph's last node: its "texture" input drawn, uploaded
// pin roles of texture nodes (nodes' common ones: PinColor, PinShape, PinSeed)
zox_tag(PinTexture);
zox_tag(PinCorner);
zox_tag(PinInset);
zox_tag(PinWidth);
zox_tag(PinGradient);
zox_tag(PinLight);
zox_tag(PinDark);
zox_tag(PinAmount);
zox_tag(PinFill);
zox_tag(PinThickness);
zox_tag(PinRim);
zox_tag(PinRadius);
zox_tag(TilemapTextureLinks); // links a tilemap to all its block textures, in order
zoxc_arrayd(TextureData, color)
zoxc_arrayd(TilemapUVs, float2)
// a model's picture's depths, its pixels in order: 0 none of it there, 1 its side's first voxels, one more each voxel in
//  (meshing3's model bake node writes them, the shade and outline nodes read them)
zoxc_arrayd(TextureDepth, byte)
zoxc_byte(VoxBakeSide);         // the side of its model (ModelLink) a texture is of
zoxc_color(GlowColor);          // behind a model's icon, its alpha its strength (0 none)
// animated textures: every frame's pixels back to back, TextureData the one shown (texture_animate_system)
zoxc_arrayd(TextureFrames, color)
zoxc_float(TextureFrameRate);   // frames a second
zoxc_byte(TextureFrame);        // the frame it shows (texture_animate_system)
zoxc_byte(TextureFrameTarget);  // the frame it heads for, a frame at a time (crack_texture_system)
// cracks (gen/crack.c): a cube's voxels each the frame it cracks on (255 never), drawn as a crack vox (models) or on
//  its faces' texture (CrackTexture, the low option)
zoxc_arrayd(VoxCracks, byte)
zox_tag(CrackTexture);

// the frame an animation shows at a time
static inline byte texture_frame_at(double time, float rate, int count) {
    return count > 0 ? (byte) ((long) (time * rate) % count) : 0;
}
// zoxc_entities(TextureLinks)
// Voxes
zox_tag(VoxTexture);
zox_tag(CenterVoxTexture);

void zox_components_textures(ecs* world) {
    // entity types
    zoxd_tag(Texture);    // RGBA
    zoxd_tag(TextureRGB);
    zoxd_tag(Tilemap);
    zoxd_tag(Tilemap2);
    zoxd_tag(VoxTexture);
    // Properties
    zoxd_tag(FixToLayout);
    // Events
    zoxd_tag(TextureDirty);
    zoxd_tag(GenerateTilemap);
    zoxd_tag(GenerateTilemapUVs);
    zoxd_tag(GenerateVoxTexture);
    // Data
    // zoxd_uint(TilemapIndex);
    zoxd_byte(OutlineThickness);
    zoxd_byte(FrameCorner);
    zoxd_double(AnimateTexture);
    zoxd_int2(TilemapSize);
    zoxd_nf_link(TextureLink);
    zoxd_tag(TextureGraph);
    zoxd_tag(TextureGraphPreview);
    zoxd_tag(FillNode);
    zoxd_tag(FillShape2Node);
    zoxd_tag(GradientNode);
    zoxd_tag(BevelNode);
    zoxd_tag(NoiseNode);
    zoxd_tag(OutlineNode);
    zoxd_tag(VaryNode);
    zoxd_tag(BorderNode);
    zoxd_tag(GlowNode);
    zoxd_tag(ShadeNode);
    zoxd_tag(WaterNode);
    zoxd_tag(TextureOutputNode);
    zoxd_tag(PinTexture);
    zoxd_tag(PinCorner);
    zoxd_tag(PinInset);
    zoxd_tag(PinWidth);
    zoxd_tag(PinGradient);
    zoxd_tag(PinLight);
    zoxd_tag(PinDark);
    zoxd_tag(PinAmount);
    zoxd_tag(PinFill);
    zoxd_tag(PinThickness);
    zoxd_tag(PinRim);
    zoxd_tag(PinRadius);
    zoxd_nf_links(TilemapTextureLinks);
    zoxd_arrayd(TextureData);
    zoxd_arrayd(TilemapUVs);
    zoxd_arrayd(TextureDepth);
    zoxd_byte(VoxBakeSide);
    zoxd_color(GlowColor);
    zoxd_arrayd(TextureFrames);
    zoxd_float(TextureFrameRate);
    zoxd_byte(TextureFrame);
    zoxd_byte(TextureFrameTarget);
    zoxd_arrayd(VoxCracks);
    zoxd_tag(CrackTexture);
    // Generation Types (obsolete)
    zoxd_tag(NoiseTexture);
    zoxd_tag(DirtTexture);
    zoxd_tag(GrassTexture);
    zoxd_tag(SandTexture);
    zoxd_tag(StoneTexture);
    zoxd_tag(ObsidianTexture);
    zoxd_tag(CenterVoxTexture);
}
