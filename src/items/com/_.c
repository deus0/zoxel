zox_tag(Item);
zox_tag(ItemBlock);
zox_tag(ItemVox);
zox_tag(ItemConsumable);
zox_tag(Coin);              // money: a metal's coin, its value level a ByteValue (ins/coin.c)
zox_tag(Sword);             // a held blade of a metal (models/ins/sword.c), swung when used (sys/swing.c)
// its own placement, from where it'd sit, in its blueprint's voxels (32 a side): held, from its voxels' middle in the
//  palm (a sword's grip in it, actions/sys/hold.c); worn, from its slot's place (a helm down over the head, parts combine)
zoxc_int3(ItemOffset);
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
zox_tag(WieldSkill);         // a weapon's skill (a sword's slash): given the weapon, it's worn on the back and its skill
                             //  goes on the action bar, picked it's drawn (actions/eve/wield.c)

void zox_components_items(ecs* world) {
    zoxd_tag(Item);
    zoxd_tag(ItemBlock);
    zoxd_tag(ItemVox);
    zoxd_tag(ItemConsumable);
    zoxd_tag(Coin);
    zoxd_tag(Sword);
    zoxd_int3(ItemOffset);
    zoxd_byte(Quantity);
    zoxd_tag(QuantityDirty);
    zoxd(ItemPlaceAim);
    // Links
    zoxd_nf_link(ItemLink);
    // an item's count, saved in its owner's journal (saves)
    zox_add(zox_id(Quantity), Saved);
    zoxd_nf_link(WieldSkill);
}
