// a map's view (MapView): the land round the player, a texel blocks_per_texel blocks, from its tunks' top down
//  colours (tunk_map_colors), flipped as maps are (zox_maps_flip_x, zox_maps_flip_z)
//  - redrawn when the player moves a texel (per texel, it moved a whole tunk at a time), when a tunk's colours
//    change (TunkMapsVersion), and every map_view_retry seconds while a tunk it shows isn't there or made yet
//  - no texture made per tunk, no tunk's colours made twice: moving across a tunk only makes the newly seen ones'
//  - its texels across and up from its size (MapTexelPixels a texel): resized, it shows more or less land, its blocks
//    as big as they were
const double map_view_retry = 0.25;

static inline int map_floor_div(int a, int b) {
    return a >= 0 ? a / b : -((-a + b - 1) / b);
}

// what a map view shows: the block at its middle, blocks a texel and texels across and up
//  - round the player, its blocks (texels x blocks a texel) as its map's zoom sets; a pan view (the big map,
//    ListPannable: ui elements2 fun/pan.c) its scroll moves it off the player, its zoom shows its blocks / zoom, at the
//    fewest blocks a texel that keep it to its texels (zoomed in: fewer, bigger texels)
typedef struct {
    int2 centre;
    int blocks_per_texel;
    int2 texels;
} MapLook;

MapLook map_view_look(int2 player, int blocks_per_texel, int2 texels, int2 view_size, float zoom, int2 scroll) {
    const float zoomed = zoom > 0 ? zoom : 1;
    const int2 blocks = {
        int_max(1, (int) roundf(texels.x * blocks_per_texel / zoomed)),
        int_max(1, (int) roundf(texels.y * blocks_per_texel / zoomed)) };
    const int bpt = int_max(1, (blocks.x + texels.x - 1) / int_max(1, texels.x));
    const int2 shown = { int_max(1, blocks.x / bpt), int_max(1, blocks.y / bpt) };
    const float ppt = view_size.x / (float) shown.x;    // pixels a texel
    const int sx = zox_maps_flip_x ? -1 : 1, sz = zox_maps_flip_z ? -1 : 1;
    // scrolled right shows what's right of the player, up what's up (pan_view_pan: content follows the pointer)
    const int2 at = { player.x + (int) roundf(scroll.x / ppt) * bpt * sx, player.y + (int) roundf(-scroll.y / ppt) * bpt * sz };
    return (MapLook) { { map_floor_div(at.x, bpt) * bpt, map_floor_div(at.y, bpt) * bpt }, bpt, shown };
}

// where a block is on a view (pixels from its middle): its player's arrow, the other players' markers; round player,
//  or a pan view (the big map) as it was drawn, off the player
float2 map_view_pixel(ecs* world, entity view, float2 block, float2 player) {
    const int texels = zox_getv(view, TextureSize).x;
    const byte drawn = zox_has(view, ListPannable) && zox_has(view, MapDrawnBlocks) && zox_getv(view, MapDrawnBlocks);
    const int bpt = drawn ? zox_getv(view, MapDrawnBlocks) : zox_getv(view, MapBlocksPerTexel);
    const float2 centre = drawn ? int2_to_float2(zox_getv(view, MapDrawnAt)) : player;
    const float ppb = (zox_has(view, LayoutSize) ? zox_getv(view, LayoutSize).x : texels) / (float) int_max(1, texels * bpt);
    return (float2) {
        (block.x - centre.x) * ppb * (zox_maps_flip_x ? -1 : 1),
        (block.y - centre.y) * ppb * (zox_maps_flip_z ? -1 : 1) };
}

// draws the view round block at, returns 1 if every tunk it shows had its colours
byte draw_map_view(ecs* world, entity terrain, int2 at, int2 texels, int blocks_per_texel, TextureData* data, const color* old, int2 old_at) {
    const int tunk_length = octree_size(zox_getv(terrain, NodeDepth));
    const TunkLinks* tunks = zox_get(terrain, TunkLinks);
    const int sx = zox_maps_flip_x ? -1 : 1, sz = zox_maps_flip_z ? -1 : 1;
    byte whole = 1;
    int2 last_tunk = int2_hidden;
    const TunkMapColors* colors = NULL;
    int side = 0;
    for (int ty = 0; ty < texels.y; ty++) {
        for (int tx = 0; tx < texels.x; tx++) {
            const int2 block = {
                at.x + (tx - texels.x / 2) * blocks_per_texel * sx,
                at.y + (ty - texels.y / 2) * blocks_per_texel * sz
            };
            const int2 tunk_position = { map_floor_div(block.x, tunk_length), map_floor_div(block.y, tunk_length) };
            if (!int2_equals(tunk_position, last_tunk)) {
                last_tunk = tunk_position;
                const entity tunk = int2_hashmap_get(tunks->value, tunk_position);
                colors = tunk_map_colors(world, tunk) ? zox_get(tunk, TunkMapColors) : NULL;
                side = colors ? (int) sqrtf((float) colors->length) : 0;
                whole &= colors != NULL;
            }
            color c = color_black;
            if (!colors && old) {
                // not made yet: keep what was drawn there before
                const int ox = (block.x - old_at.x) / blocks_per_texel * sx + texels.x / 2;
                const int oy = (block.y - old_at.y) / blocks_per_texel * sz + texels.y / 2;
                if (ox >= 0 && ox < texels.x && oy >= 0 && oy < texels.y) {
                    c = old[ox + oy * texels.x];
                }
            } else if (colors) {
                const int lx = (block.x - tunk_position.x * tunk_length) * side / tunk_length;
                const int lz = (block.y - tunk_position.y * tunk_length) * side / tunk_length;
                c = colors->value[lx + lz * side];
            }
            data->value[tx + ty * texels.x] = c;
        }
    }
    return whole;
}

void map_view_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(MapBlocksPerTexel);
    zox_sys_out(MapDrawnAt);
    zox_sys_out(MapDrawnVersion);
    zox_sys_out(MapDrawnWhole);
    zox_sys_out(MapDrawnTime);
    zox_sys_out(TextureData);
    zox_sys_out(TextureSize);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(MapBlocksPerTexel, blocks_per_texel);
        zox_sys_o(MapDrawnAt, drawn_at);
        zox_sys_o(MapDrawnVersion, drawn_version);
        zox_sys_o(MapDrawnWhole, drawn_whole);
        zox_sys_o(MapDrawnTime, drawn_time);
        zox_sys_o(TextureData, data);
        zox_sys_o(TextureSize, size);
        const entity map = zox_get_parent(world, zox_get_parent(world, e));
        const entity terrain = zox_valid(map) ? zox_get_link(world, map, TerrainLink) : 0;
        const entity player = zox_valid(map) ? zox_get_link(world, map, PlayerLink) : 0;
        const entity character = zox_valid(player) ? zox_get_link(world, player, CharacterLink) : 0;
        if (!zox_valid(terrain) || !zox_valid(character) || !zox_has(terrain, TunkLinks)) {
            continue;
        }
        // its texels: its size over a texel's pixels, or as its map's zoom sets (a bare view, its size its texels)
        const int texels_zoom = (2 * zox_getv(map, MapZoom) + 1) * octree_size(zox_getv(terrain, NodeDepth)) /
            blocks_per_texel->value;
        const byte sized = zox_has(e, LayoutSize) && zox_has(e, MapTexelPixels) && zox_getv(e, MapTexelPixels) > 0;
        const int2 view_size = zox_has(e, LayoutSize) ? zox_getv(e, LayoutSize) : int2_single(texels_zoom);
        const float texel_pixels = sized ? zox_getv(e, MapTexelPixels) : 1;
        const int2 texels_base = sized ? (int2) { int_max(1, (int) roundf(view_size.x / texel_pixels)),
            int_max(1, (int) roundf(view_size.y / texel_pixels)) } : int2_single(texels_zoom);
        const float scale = zox_getv(terrain, BlockScale);
        const float3 position = zox_getv(character, Position3D);
        const int2 block = { (int) floorf(position.x / scale), (int) floorf(position.z / scale) };
        const byte pans = zox_has(e, ListPannable);
        const MapLook look = map_view_look(block, blocks_per_texel->value, texels_base, view_size,
            pans ? zox_getv(e, ListZoom) : 1, pans ? (int2) { zox_getv(e, ListScrollX), zox_getv(e, ListScrollY) } : int2_zero);
        const int2 texels = look.texels;
        const int version = zox_has(terrain, TunkMapsVersion) ? zox_getv(terrain, TunkMapsVersion) : 0;
        const byte zoomed = !zox_has(e, MapDrawnBlocks) || zox_getv(e, MapDrawnBlocks) != look.blocks_per_texel;
        const byte resized = !int2_equals(size->value, texels);
        const byte moved = zoomed || resized || !int2_equals(look.centre, drawn_at->value) ||
            version != drawn_version->value;
        if (!moved && (drawn_whole->value || zox_current_time - drawn_time->value < map_view_retry)) {
            continue;
        }
        color* old = NULL;
        if (!resized && data->length == texels.x * texels.y) {
            if (!zoomed) {
                old = malloc(sizeof(color) * data->length);
                memcpy(old, data->value, sizeof(color) * data->length);
            }
        } else {
            size->value = texels;
            resize_TextureData(data, texels.x * texels.y);
        }
        drawn_whole->value = draw_map_view(world, terrain, look.centre, texels, look.blocks_per_texel, data, old,
            drawn_at->value);
        if (old) {
            free(old);
        }
        drawn_at->value = look.centre;
        zox_setv(e, MapDrawnBlocks, look.blocks_per_texel);
        drawn_version->value = version;
        drawn_time->value = zox_current_time;
        zox_add(e, TextureDirty);
    }
    zox_sys_on_end();
} zoxd_system(map_view_system);
