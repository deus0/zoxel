// A dungeon's blocks, its walls, floor and ceiling: dark stone cut big, a deep black between, a stone here and there an
//  old stain (the realm's soul colour). Harder to break than a home's bricks
//  - worn: how far its dark goes to its hue's middle: a theme's darks (45 of 255) lit in full are still near black, so with
//    none a light hardly showed on the wall it's in
#define dungeon_block_health ((float2) { 24, 32 })

static entity spawn_dungeon_block(ecs* world, entity realm, lint realm_seed, const char* name, const theme_pick pick, float worn,
    BlockMotif motif)
{
    const lint seed = seed_of(realm_seed, name, 0);
    const color fill = vary_color(color_mix(realm_color(world, realm, pick),
        realm_color(world, realm, (theme_pick) { pick.harmony, &zox_id(ColorMid), pick.chroma }), worn), seed, 0.2f);
    const color stain = realm_color(world, realm, (theme_pick) theme_pick_soul);
    const entity model = spawn_model_motif_colored(world, name, realm, seed, fill, stain, stain, motif, 0);
    const entity e = spawn_realm_block_solid(world, prefab_block_baked, realm, seed, name, fill, model, 0);
    zox_setv(e, BlockHealth, dungeon_block_health);
    link_hit_sound(world, e, realm, &hit_sound_stone);
    return e;
}
