// tst: texture_graybox, the graybox graph (a block's texture in graybox mode) as the old generator drew a whole texture
//  - its ring black, its inside 125 grey, all opaque
//  - run: bash bsh/tst.sh texture_graybox
void zox_tst_texture_graybox_check(ecs* world) {
    const int2 size = int2_single(16);
    const entity e = zox_new();
    zox_setv(e, TextureSize, size);
    TextureData data = { 0 };
    texture_stack_run(world, e, texture_graph_graybox, &data, size);
    int wrong = data.length != size.x * size.y;
    for (int y = 0; y < size.y && !wrong; y++) {
        for (int x = 0; x < size.x; x++) {
            const byte on_ring = x == 0 || y == 0 || x == size.x - 1 || y == size.y - 1;
            const color expect = on_ring ? (color) { 0, 0, 0, 255 } : texture_graybox_color;
            wrong += !color_equal(data.value[y * size.x + x], expect);
        }
    }
    zox_tst_check(!wrong, "[%i] pixels wrong in the graybox", wrong);
    free(data.value);
    zox_delete(e);
}
