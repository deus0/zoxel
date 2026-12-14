zoxc_float(ConsumeValue);   // amount added to the consumed stat
zox_tag(ConsumeStat);       // links a consumable to the realm stat it restores
zox_tag(ItemDrink);         // a consumable drunk in sips (a potion), its NodeGraphLink its model's graph

void zox_components_consumables(ecs* world) {
    zoxd_float(ConsumeValue);
    zoxd_nf_link(ConsumeStat);
    zoxd_tag(ItemDrink);
}
