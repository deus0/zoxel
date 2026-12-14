// a texture drawn again by its graph (NodeGraphLinker, core Generate: ins/graph.c); a generator's has its own tag
//  (generate_begin(GenerateTilemap))
void texture_generate(ecs* world, entity e) {
    if (zox_has(e, NodeGraphLinker)) {
        zox_setv(e, Generate, zox_dirty_trigger);
    }
}

// its colours changed (FillColor, OutlineColor): drawn again, but a mask (TextureMask), coloured as it's drawn
void texture_recolor(ecs* world, entity e) {
    if (!zox_has(e, TextureMask)) {
        texture_generate(world, e);
    }
}

// a texture still being drawn: its Generate pending, its graph's process running (Generating), or its generator's (Generating)
byte texture_generating(ecs* world, entity e) {
    if (zox_has(e, NodeGraphLinker)) {
        return (zox_getv(e, Generate) && zox_getv(e, Generate) <= zox_dirty_active) || zox_has(e, Generating);
    }
    return zox_has(e, Generating);
}
