#define realm_blocks_row 7      // blocks a picture

// what --blocks draws and how far it is (dbg/realm_blocks.c)
typedef struct {
    char names[256];    // --blocks: names, all or items
    char out[256];      // --blocks-out: where its pictures go
    int realms;         // --blocks-realms: seeds 1 to this
    byte stage;
    int seed;
    int page;
    int frames;         // in its stage
    entity realm;
    entity cameras[realm_blocks_row];
    entity models[realm_blocks_row];
    entity clones[realm_blocks_row];
    entity labels[realm_blocks_row];
    char texts[realm_blocks_row][24];
} realm_blocks_view;

zox_tag(ViewRealmBlocks);       // drawing its pictures (--blocks), until the last
zoxc(RealmBlocksView, realm_blocks_view);

void zox_components_debug(ecs* world) {
    zoxd_tag(ViewRealmBlocks);
    zoxd(RealmBlocksView);
}
