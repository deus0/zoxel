// a chest's block vox (fun/lid.c chest_on_spawned): its one model, whole while shut; opened, two copies of that model
//  cut by its lid's mask (chest_mask_part) stand in for it, its lid swung open about its back edge
zoxc_byte(ChestOpen);           // 1 open, 0 shut: what its lid swings to (someone has it open)
zoxc_float(ChestSwing);         // 0 shut to 1 open, eased to ChestOpen (sys/lid.c)
zoxc_float3(ChestRestPosition); // its centre (its parts', shut)
zoxc_float4(ChestRestRotation); // its turn (its direction)
zoxc_float(ChestScale);         // a block's length here
zox_tag(ChestLidLink);          // its lid part
zox_tag(ChestBodyLink);         // its body part
// a part of a chest (prefab_chest_part): a vox cloned from its block's model (CloneVox), then masked once cloned
zoxc_byte(ChestPart);           // chest_part_body or chest_part_lid
zoxc_byte(ChestPartMasked);     // 1 once its mask is cut (sys/parts.c)
// a chest's contents: an entity in its chunk at its block, its slots (spawn_slots) holding its items, made the
//  first time it's opened (its loot rolled then, its block's active bit set: looted, saved with its chunk)
zox_tag(ChestContents);
zox_tag(ChestSlotsLink);    // its contents' slots
// a character opening a chest (chest_use, maybe on a worker): chest_use_system opens it on the main thread
zoxc_int3(ChestUseBlock);
zox_tag(ChestUse);
// the window of an open chest (on its player's canvas): what it shows, the vox whose lid it opened
zox_tag(ChestWindow);
zox_tag(ChestContentsLink);
zox_tag(ChestVoxLink);
zox_tag(ChestOpenedInventory);  // the inventory window it opened (closed with it), 0 if it was open already
zox_tag(ChestWindowLink);       // a player's open chest window

void zox_components_chests(ecs* world) {
    zoxd_byte(ChestOpen);
    zoxd_float(ChestSwing);
    zoxd_float3(ChestRestPosition);
    zoxd_float4(ChestRestRotation);
    zoxd_float(ChestScale);
    zoxd_nf_link(ChestLidLink);
    zoxd_nf_link(ChestBodyLink);
    zoxd_byte(ChestPart);
    zoxd_byte(ChestPartMasked);
    zoxd_tag(ChestContents);
    zoxd_nf_link(ChestSlotsLink);
    zoxd_int3(ChestUseBlock);
    zoxd_tag(ChestUse);
    zoxd_tag(ChestWindow);
    zoxd_nf_link(ChestContentsLink);
    zoxd_nf_link(ChestVoxLink);
    zoxd_nf_link(ChestOpenedInventory);
    zoxd_nf_link(ChestWindowLink);
}
