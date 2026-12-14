// a 3D text drawn as one element (texts' TextGlyphMap): its mesh a quad a letter, its texture its look's glyph map (a
//  link, no texture of its own), coloured as a glyph's mask is; no glyph entities (name labels, markers)
entity spawn_prefab_text3_mapped(ecs* world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("text3_mapped");
    zox_add(e, TextGlyphMap);
    zox_add(e, Element3);
    zox_add(e, TexturedMesh3);
    zox_add(e, Mesh);
    zox_add(e, MeshIndicies);
    zox_add(e, MeshVertices);
    zox_add(e, MeshUVs);
    zox_add(e, MeshColors);
    zox_set(e, MeshGPULink, { 0 });
    zox_set(e, UvsGPULink, { 0 });
    zox_set(e, ColorsGPULink, { 0 });
    zox_set(e, MeshRenderCount, { 0 });
    zox_set(e, Brightness, { 1 });
    zox_set(e, Alpha, { 1 });
    zox_add(e, TextureMask);
    zox_add(e, MaskBackdrop);
    zox_setv(e, FillColor, color_white);
    zox_setv(e, OutlineColor, color_black);
    zox_add(e, PreInitialize);
    return e;
}
