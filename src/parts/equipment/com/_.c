zox_tag(EquipItem);
zox_tag(GenerateGear);  // a realm's gear to make: its work
zox_tag(GeneratePartGear);  // a realm's gear made from its body parts: its work
zox_tag(EquipSlot);
zox_tag(Equipped);       // an item worn in an equip slot, saved: a restored body wears it again
zox_tag(TakenOff);       // an item its wearer took off, saved: not worn again by itself (a sword put on the action bar)
zox_tag(HatSlot);
zox_tag(MenuEquipment);
zox_tag(EquipFrame);
zox_tag(EquipIcon);
zox_tag(Hat);
zox_tag(ShirtSlot);      // over the chest (body_anchor_over)
zox_tag(Shirt);
zox_tag(ShortsSlot);     // over the hips
zox_tag(Shorts);
zox_tag(ShoeSlot);       // over a foot, one a foot
zox_tag(Shoes);          // a shoe, worn in each ShoeSlot
zox_tag(RippedCloth);       // intentional holes/tears: skip the ordinary shirt front-coverage check
zox_tag(ArmourSlot);        // over the chest, over its shirt
zox_tag(ShoulderGuardSlot); // over a shoulder
zox_tag(GloveSlot);         // over a hand
zox_tag(LegGuardSlot);      // over a calf
zox_tag(ArmGuardSlot);      // over an upper arm
zox_tag(BracerSlot);        // over a forearm
zox_tag(ThighGuardSlot);    // over a thigh
zox_tag(BackSlot);          // on the chest's back: an action bar item worn there while not held (a sword)
zox_tag(Plate);             // a plate armour piece (ins/plate.c), a set of them worn together (a guard's)
zox_tag(SlotDrawn);          // its item is out in the hand (a sword drawn), the slot still its own: not drawn on the body
zox_tag(SlotFlipped);       // what it holds hangs upside down, its own offset turned with it (a sword on the back, hilt up)

void add_tag_equip_slot(ecs* world, entity e) {
    if (zox_valid(e)) zox_add(e, EquipSlot);
}

void add_tag_shirt_slot(ecs* world, entity e) {
    if (zox_valid(e)) zox_add(e, ShirtSlot);
}

void add_tag_shorts_slot(ecs* world, entity e) {
    if (zox_valid(e)) zox_add(e, ShortsSlot);
}

void add_tag_shoe_slot(ecs* world, entity e) {
    if (zox_valid(e)) zox_add(e, ShoeSlot);
}

void add_tag_hat_slot(ecs* world, entity e) {
    if (zox_valid(e)) zox_add(e, HatSlot);
}

void zox_components_equipment(ecs* world) {
    zoxd_tag(EquipItem);
    zoxd_tag_event(GenerateGear);
    zoxd_tag_event(GeneratePartGear);
    zoxd_tag(EquipSlot);
    zoxd_tag(Equipped);
    zox_add(zox_id(Equipped), Saved);
    zoxd_tag(TakenOff);
    zox_add(zox_id(TakenOff), Saved);
    zoxd_tag(HatSlot);
    zoxd_tag(MenuEquipment);
    zoxd_tag(EquipFrame);
    zoxd_tag(EquipIcon);
    zoxd_tag(Hat);
    zoxd_tag(ShirtSlot);
    zoxd_tag(Shirt);
    zoxd_tag(ShortsSlot);
    zoxd_tag(Shorts);
    zoxd_tag(ShoeSlot);
    zoxd_tag(Shoes);
    zoxd_tag(RippedCloth);
    zoxd_tag(ArmourSlot);
    zoxd_tag(ShoulderGuardSlot);
    zoxd_tag(GloveSlot);
    zoxd_tag(LegGuardSlot);
    zoxd_tag(ArmGuardSlot);
    zoxd_tag(BracerSlot);
    zoxd_tag(ThighGuardSlot);
    zoxd_tag(BackSlot);
    zoxd_tag(SlotFlipped);
    zoxd_tag(SlotDrawn);
    zoxd_tag(Plate);
}
