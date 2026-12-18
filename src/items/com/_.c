zox_tag(Item);
zox_tag(ItemBlock);
zox_tag(ItemVox);
zox_tag(ItemConsumable);
zox_tag(Coin);              // money: a metal's coin, its value level a ByteValue (ins/coin.c)
zox_tag(Sword);             // a held blade of a metal (models/ins/sword.c)
zoxc_byte(Quantity);
zox_tag(QuantityDirty);
// where a block goes: its terrain and realm, its base cell, its value, size, turn and block data (item_place_plan)
typedef struct {
    entity terrain;
    entity realm;
    int3 base;
    int3 size;
    byte value;
    byte direction;
    byte data;
} BlockPlace;
zoxc(ItemPlaceAim, BlockPlace);   // a block item's place, planned at its swing's start (what its preview showed)
// Links
zox_tag(ItemLink);

void zox_components_items(ecs* world) {
    zoxd_tag(Item);
    zoxd_tag(ItemBlock);
    zoxd_tag(ItemVox);
    zoxd_tag(ItemConsumable);
    zoxd_tag(Coin);
    zoxd_tag(Sword);
    zoxd_byte(Quantity);
    zoxd_tag(QuantityDirty);
    zoxd(ItemPlaceAim);
    // Links
    zoxd_nf_link(ItemLink);
}
