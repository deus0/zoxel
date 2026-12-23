// tst: texture_border, a block's plain texture and its tilemap follow the Outlines setting (set_block_texture_outline)
//  - its corner black with an outline, its fill's without one, black again: drawn again each time, its middle the same
//  - the tilemap it's on drawn again after it
//  - run: bash bsh/tst.sh texture_border
static entity zox_tst_tb_texture;
static entity zox_tst_tb_tilemap;
static color zox_tst_tb_corners[3];
static color zox_tst_tb_tiles[3];
static color zox_tst_tb_middles[3];
static int zox_tst_tb_stage;
static int zox_tst_tb_frames;

static byte zox_tst_texture_border_ready(ecs* world) {
    if (!zox_tst_tb_texture) {
        zox_tst_tb_texture = spawn_texture_dirt(world, prefab_texture, 7, (color) { 120, 160, 90, 255 });
        zox_set(zox_tst_tb_texture, TextureSize, { int2_single(16) });
        texture_generate(world, zox_tst_tb_texture);
        zox_instance(prefab_tilemap);
        zox_tst_tb_tilemap = e;
        zox_link(world, e, TilemapTextureLinks, zox_tst_tb_texture);
        zox_setv(e, TilemapSize, int2_single(1));
        generate_begin(world, e, zox_id(GenerateTilemap));
        return 0;
    }
    zox_tst_waiting = "the texture and its tilemap";
    if (++zox_tst_tb_frames < 4 || texture_generating(world, zox_tst_tb_texture) || zox_has(zox_tst_tb_tilemap, GenerateTilemap)) {
        return 0;
    }
    const TextureData* data = zox_get(zox_tst_tb_texture, TextureData);
    const TextureData* tiles = zox_get(zox_tst_tb_tilemap, TextureData);
    if (data->length != 256 || tiles->length != 256) {
        return zox_tst_tb_frames > 240;
    }
    zox_tst_tb_corners[zox_tst_tb_stage] = data->value[0];
    zox_tst_tb_middles[zox_tst_tb_stage] = data->value[8 * 16 + 8];
    zox_tst_tb_tiles[zox_tst_tb_stage] = tiles->value[0];
    if (++zox_tst_tb_stage == 3) {
        return 1;
    }
    zox_tst_tb_frames = 0;
    set_block_texture_outline(world, zox_tst_tb_stage == 2);
    return 0;
}

static void zox_tst_texture_border_check(ecs* world) {
    zox_tst_check(zox_tst_tb_stage == 3, "drawn [%i] times of 3", zox_tst_tb_stage);
    for (int i = 0; i < 3; i++) {
        const byte outlined = i != 1;
        zox_tst_check(color_equal(zox_tst_tb_corners[i], color_black) == outlined, "outline [%i] corner [%i %i %i]", outlined,
            zox_tst_tb_corners[i].r, zox_tst_tb_corners[i].g, zox_tst_tb_corners[i].b);
        zox_tst_check(color_equal(zox_tst_tb_tiles[i], zox_tst_tb_corners[i]), "outline [%i] isn't on the tilemap", outlined);
        zox_tst_check(color_equal(zox_tst_tb_middles[i], zox_tst_tb_middles[0]), "outline [%i] changed the middle", outlined);
    }
    zox_delete(zox_tst_tb_tilemap);
    zox_delete(zox_tst_tb_texture);
}
