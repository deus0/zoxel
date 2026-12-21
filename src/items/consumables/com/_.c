zoxc_float(ConsumeValue);   // amount added to the consumed stat
zox_tag(ConsumeStat);       // links a consumable to the realm stat it restores
zox_tag(GenerateConsumables);  // a realm's consumables to make: its work
zox_tag(ItemDrink);         // a consumable drunk in sips (a potion), its NodeGraphLink its model's graph
zox_tag(ItemConsumableNode);  // an item graph's: PinA "item" made a consumable of PinB "stat" by PinC "value", its times its own

void zox_components_consumables(ecs* world) {
    zoxd_float(ConsumeValue);
    zoxd_nf_link(ConsumeStat);
    zoxd_tag_event(GenerateConsumables);
    zoxd_tag(ItemDrink);
    zoxd_tag(ItemConsumableNode);
}
