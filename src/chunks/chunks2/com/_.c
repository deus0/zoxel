typedef byte (*Tile2At)(lint seed, int2 tile);    // a game's 2D world: the block at a tile, 0 none
zox_tag(Chunk2);
zox_tag(Chunk2Parent);
zox_tag(Chunk2NeighborLink);
zoxc_int2(Chunk2Position);

// The chunk owns the root and all of its descendants. Leaves store BlockIndex values.
typedef struct { void* ptr; byte value; } TileNode;
zoxc_quadtree(TileNode, 0);

void zox_components_chunks2(ecs* world) {
    zoxd_tag(Chunk2);
    zoxd_tag(Chunk2Parent);
    zoxd_nf_links(Chunk2NeighborLink);
    zoxd_int2(Chunk2Position);
    zoxd_quadtree(TileNode);
}
