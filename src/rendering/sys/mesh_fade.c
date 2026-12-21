// Fading meshes in and out (doc/design/blocks.md): a chunk mesh or block vox appearing is dithered in over
//  mesh_fade_time, an old lod's mesh dithered out as its new one comes in (the other pixels: no holes), no sorting
//  - MeshFade its hidden part, MeshFading while it changes; a mesh not yet drawn (MeshRenderCount 0) waits, one
//    built empty stops fading
//  - a block vox streamed out fades out let go of its voxel, back in if loaded again first (vodes3 sys/despawn.c)
//  - tst mesh_fade, mesh_fade_pixels, vode_fade_out
float mesh_fade_time = 0.4f;

// the shaders' fade: its hidden part, less than 0 leaving (the pixels a coming one leaves)
static inline float mesh_fade_of(ecs* world, entity e) {
    if (!zox_has(e, MeshFading)) {
        return 0;
    }
    const float hidden = zox_getv(e, MeshFade);
    return zox_has(e, MeshFadeOut) ? -hidden : hidden;
}

// appearing: from hidden, drawn again (its Disabled off) or new; one still leaving turns back from where it was
static inline void mesh_fade_in(ecs* world, entity e) {
    if (zox_has(e, MeshFadeOut)) {
        zox_remove(e, MeshFadeOut);
    } else {
        zox_setv(e, MeshFade, 1);
    }
    zox_add(e, MeshFading);
}

// leaving: still drawn (its fade out render) till hidden
static inline void mesh_fade_out(ecs* world, entity e) {
    zox_setv(e, MeshFade, 0);
    zox_add(e, MeshFading);
    zox_add(e, MeshFadeOut);
}

void mesh_fade_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    const float step = mesh_fades && mesh_fade_time > 0 ? (float) zox_delta_time / mesh_fade_time : 1;
    zox_sys_begin();
    zox_sys_out(MeshFade);
    zox_sys_in(MeshRenderCount);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(MeshFade, fade);
        const byte out = zox_has(e, MeshFadeOut);
        // not drawn yet waits to fade in once drawn; built with nothing to draw (an air chunk's) has nothing to fade,
        //  it was fading for good (idle's 982 chunk meshes, walked each frame in a table of their own)
        if (!out && MeshRenderCount_ && !MeshRenderCount_[i].value &&
            (!zox_has(e, MeshBuilt) || zox_has(e, BuildMesh) || zox_has(e, MeshDirty)))
        {
            continue;
        }
        fade->value = out ? fade->value + step : fade->value - step;
        if (fade->value > 0 && fade->value < 1) {
            continue;
        }
        fade->value = out ? 1 : 0;
        zox_remove(e, MeshFading);
        if (out) {
            zox_remove(e, MeshFadeOut);
        }
    }
    zox_sys_on_end();
} zoxd_system(mesh_fade_system);
