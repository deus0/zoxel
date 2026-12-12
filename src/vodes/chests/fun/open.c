// A chest opened: its contents (made and its loot rolled the first time), its window beside the inventory, its lid
//  swung open; shut again from its window (Escape, its window closed, walking off, dying)
#define chest_slots_count 16
#define chest_loot_min 2
#define chest_loot_max 5                // items rolled at most
#define chest_reach 4.0f                // blocks: further from it and it shuts
#define chest_loot_consumable 0         // a roll's kinds
#define chest_loot_block 1
#define chest_loot_hat 2
const char* chest_window_header = "Chest";

// a chest's seed: its realm's and its block, the same chest the same loot
static inline uint chest_seed(uint realm_seed, int3 block) {
    return seed_rand(realm_seed ^ seed_rand((uint) block.x * 73856093u ^ (uint) block.y * 19349663u ^ (uint) block.z * 83492791u));
}

// its loot from its seed, pure: how many, each one's kind, its quantity, and a pick (which block)
typedef struct {
    byte count;
    byte kinds[chest_loot_max];
    byte quantities[chest_loot_max];
    uint picks[chest_loot_max];
} ChestLoot;

static inline void chest_loot_roll(uint seed, ChestLoot* loot) {
    uint rng = seed_stream(seed, 1);
    loot->count = seed_next_range(&rng, chest_loot_min, chest_loot_max + 1);
    for (byte i = 0; i < loot->count; i++) {
        const int roll = seed_next_range(&rng, 0, 100);
        loot->kinds[i] = roll < 55 ? chest_loot_consumable : roll < 90 ? chest_loot_block : chest_loot_hat;
        loot->quantities[i] = loot->kinds[i] == chest_loot_hat ? 1 : seed_next_range(&rng, 1, 5);
        loot->picks[i] = seed_next(&rng);
    }
}

// a roll's realm item of its kind (its prefab), 0 if the realm has none of its kind
static inline entity chest_loot_kind_item(ecs* world, entity realm, byte kind, uint pick) {
    if (kind == chest_loot_consumable) {
        return zox_get_child_by_id(world, realm, zox_id(ItemConsumable));
    } else if (kind == chest_loot_hat) {
        return zox_get_child_by_id(world, realm, zox_id(Hat));
    }
    const BlockLinks* blocks = zox_has(realm, BlockLinks) ? zox_get(realm, BlockLinks) : NULL;
    if (!blocks || !blocks->length) {
        return 0;
    }
    for (int tries = 0; tries < blocks->length; tries++) {
        const entity block = blocks->value[(pick + tries) % blocks->length];
        const entity item = zox_valid(block) && zox_has(block, ItemLink) ? zox_get_link(world, block, ItemLink) : 0;
        if (zox_valid(item)) {
            return item;
        }
    }
    return 0;
}

// a roll's realm item: its kind's, else a consumable, else a block's (a realm without hats, tst chest_open), 0 if none
static inline entity chest_loot_item(ecs* world, entity realm, byte kind, uint pick) {
    entity item = chest_loot_kind_item(world, realm, kind, pick);
    if (!zox_valid(item)) {
        item = chest_loot_kind_item(world, realm, chest_loot_consumable, pick);
    }
    if (!zox_valid(item)) {
        item = chest_loot_kind_item(world, realm, chest_loot_block, pick);
    }
    return zox_valid(item) ? item : 0;
}

// a chest's contents in its chunk at its block, 0 if it was never opened (or its chunk reloaded)
static inline entity chest_contents_at(ecs* world, entity chunk, byte3 local) {
    entity found[zox_children_capacity];
    const uint count = zox_get_children_by_id(world, chunk, found, zox_children_capacity, zox_id(ChestContents));
    for (uint i = 0; i < count; i++) {
        if (byte3_equals(zox_getv(found[i], VoxelLocalPosition), local)) {
            return found[i];
        }
    }
    return 0;
}

// its contents made: an entity in its chunk (gone with it) holding its slots; its loot rolled into them unless it
//  was looted before (its block's active bit, saved with its chunk), then it's marked looted
static inline entity chest_contents_make(ecs* world, entity terrain, entity realm, entity chunk, byte3 local, int3 block) {
    const entity e = zox_new();
    zox_add(e, ChestContents);
    zox_set(e, VoxelLocalPosition, { local });
    zox_set_parent_non_fragment(world, e, chunk);
    // spawn_slots' own, kept: deferred (opened from a system), its children aren't found till next frame
    const entity slots = zox_new();
    zox_add(slots, SlotManager);
    zox_set_parent_non_fragment(world, slots, e);
    entity slot_list[chest_slots_count];
    for (byte i = 0; i < chest_slots_count; i++) {
        slot_list[i] = spawn_slot_non_fragment(world, slots, i);
    }
    zox_set_link(world, e, ChestSlotsLink, slots);
    if (!terrain_active_at(world, terrain, block)) {
        ChestLoot loot;
        chest_loot_roll(chest_seed(zox_has(realm, Seed) ? (uint) zox_getv(realm, Seed) : 0, block), &loot);
        byte filled = 0;
        for (byte i = 0; i < loot.count; i++) {
            const entity prefab = chest_loot_item(world, realm, loot.kinds[i], loot.picks[i]);
            if (!zox_valid(prefab)) {
                continue;
            }
            const entity item = spawn_user_item(world, e, prefab);
            zox_setv(item, Quantity, loot.quantities[i]);
            zox_set_link(world, slot_list[filled++], DataLink, item);
        }
        block_toggle(world, terrain, realm, block);     // looted: its active bit on, saved with its chunk
    }
    return e;
}

static inline void chest_mouse_lock(ecs* world, entity player, byte lock) {
    const entity mouse = zox_get_child_by_id(world, player, zox_id(Mouse));
    if (zox_valid(mouse)) {
        zox_setv(mouse, MouseLock, lock);
    }
}

// puts a character to opening the chest at block (from a worker too: deferred), chest_use_system does the rest
void chest_use(ecs* world, entity character, int3 block) {
    zox_set(character, ChestUseBlock, { block });
    zox_add(character, ChestUse);
}

// its window: its contents' slots in a grid, at the screen's left; the inventory's in the middle
static inline entity spawn_chest_window(ecs* world, entity player, entity contents) {
    const entity canvas = zox_get_link(world, player, CanvasLink);
    const entity character = zox_get_link(world, player, CharacterLink);
    const entity e = spawn_datagrid_slots(world, prefab_window, prefab_frame, prefab_icon, prefab_label2, 5 * ui_scale,
        canvas, character, zox_get_link(world, contents, ChestSlotsLink), byte2_single(4), chest_window_header,
        default_fill_color_frame_item, default_fill_color_frame_item, (float2) { 0, 0.5f }, (int2) { 8 * ui_scale, 0 },
        zox_id(ItemFrame), 0, 0, (ClickEvent) { data_ui_item_event });
    zox_add(e, ChestWindow);
    zox_set_link(world, e, ChestContentsLink, contents);
    zox_set_link(world, e, PlayerLink, player);
    return e;
}

// a chest opened (ChestUse) by a player's character: its contents, its window and the inventory's, its lid swung
//  open; its player's mouse let go, its controls off (zox_player_state_looting)
//  - its contents made, its window waits a frame: its slots and their loot are deferred till then
static inline void chest_use_open(ecs* world, entity e) {
    const entity player = zox_get_link(world, e, PlayerLink);
    const entity terrain = zox_get_link(world, e, TerrainLink);
    if (!zox_valid(player) || !zox_valid(terrain) || zox_valid(zox_get_link(world, player, ChestWindowLink))) {
        zox_remove(e, ChestUse);
        return;
    }
    const entity realm = zox_get_parent(world, terrain);
    const int3 block = zox_getv(e, ChestUseBlock);
    byte3 local;
    const entity chunk = terrain_chunk_local(world, terrain, block, &local);
    const entity kind = zox_valid(chunk) ? realm_voxel_block(world, realm, terrain_voxel_at(world, terrain, block)) : 0;
    if (!zox_valid(kind) || !zox_has(kind, BlockChest)) {
        zox_remove(e, ChestUse);
        return;
    }
    const entity contents = chest_contents_at(world, chunk, local);
    if (!contents) {
        chest_contents_make(world, terrain, realm, chunk, local, block);
        return;     // opened next frame
    }
    zox_remove(e, ChestUse);
    const entity window = spawn_chest_window(world, player, contents);
    const entity canvas = zox_get_link(world, player, CanvasLink);
    const entity inventory = zox_get_child_by_id(world, canvas, zox_id(MenuItems));
    entity opened = 0;
    if (!zox_valid(inventory) || zox_has(inventory, UIClosing)) {
        opened = spawn_menu_inventory(world, player);
    }
    zox_set_link(world, window, ChestOpenedInventory, opened);
    const entity vox = terrain_vode_at(world, terrain, block);
    if (zox_valid(vox) && zox_has(vox, ChestOpen)) {
        zox_setv(vox, ChestOpen, 1);
        spawn_sound_effect_at(world, sound_effect_door_open, zox_getv(vox, ChestRestPosition));
    }
    zox_set_link(world, window, ChestVoxLink, vox);
    zox_set(window, ChestUseBlock, { block });
    zox_set_link(world, player, ChestWindowLink, window);
    chest_mouse_lock(world, player, 0);
    movement_lock(world, e, movement_lock_chest);
    if (zox_getv(player, PlayerState) == zox_player_state_playing) {
        zox_setv(player, PlayerState, zox_player_state_looting);   // its controls off, its windows clicked
    }
}

// items in a player's slots that are its chest's (its contents' children) become its character's, items in its
//  chest's slots its contents': a transfer moves a slot's link, not its owner (a taken item went with the chunk)
static inline void chest_items_owned(ecs* world, entity character, entity contents) {
    const entity chest_slots = zox_get_link(world, contents, ChestSlotsLink);
    entity slots[zox_children_capacity];
    uint count = zox_valid(chest_slots) ? zox_get_children_by_id(world, chest_slots, slots, zox_children_capacity, zox_id(Slot)) : 0;
    for (uint i = 0; i < count; i++) {
        const entity item = zox_get_link(world, slots[i], DataLink);
        if (zox_valid(item) && zox_get_parent(world, item) == character) {
            zox_set_parent_non_fragment(world, item, contents);
        }
    }
    entity managers[zox_children_capacity];
    const uint managers_count = zox_get_children(world, character, managers, zox_children_capacity);
    for (uint m = 0; m < managers_count; m++) {
        count = zox_get_children_by_id(world, managers[m], slots, zox_children_capacity, zox_id(Slot));
        for (uint i = 0; i < count; i++) {
            const entity item = zox_get_link(world, slots[i], DataLink);
            if (zox_valid(item) && zox_get_parent(world, item) == contents) {
                zox_set_parent_non_fragment(world, item, character);
            }
        }
    }
}

// shuts a player's open chest: its windows popped out, its lid swung shut, its items owned, its controls back
void chest_close(ecs* world, entity player) {
    const entity window = zox_get_link(world, player, ChestWindowLink);
    zox_set_link(world, player, ChestWindowLink, 0);
    const entity character = zox_get_link(world, player, CharacterLink);
    if (zox_valid(window)) {
        const entity contents = zox_get_link(world, window, ChestContentsLink);
        if (zox_valid(character) && zox_valid(contents)) {
            chest_items_owned(world, character, contents);
        }
        // an item still held by its mouse: its character's
        const entity mouse = get_player_data_mouse(world, player);
        const entity held = zox_valid(mouse) ? zox_get_link(world, mouse, DataLink) : 0;
        if (zox_valid(held) && zox_valid(contents) && zox_get_parent(world, held) == contents && zox_valid(character)) {
            zox_set_parent_non_fragment(world, held, character);
        }
        const entity vox = zox_get_link(world, window, ChestVoxLink);
        if (zox_valid(vox) && zox_has(vox, ChestOpen)) {
            zox_setv(vox, ChestOpen, 0);
            spawn_sound_effect_at(world, sound_effect_door_close, zox_getv(vox, ChestRestPosition));
        }
        const entity opened = zox_get_link(world, window, ChestOpenedInventory);
        if (zox_valid(opened) && !zox_has(opened, UIClosing)) {
            ui_pop_out(world, opened);
        }
        if (!zox_has(window, UIClosing)) {
            ui_pop_out(world, window);
        }
    }
    chest_mouse_lock(world, player, 1);
    if (zox_valid(character)) {
        movement_unlock(world, character, movement_lock_chest);
    }
    if (zox_getv(player, PlayerState) == zox_player_state_looting) {
        zox_setv(player, PlayerState, zox_player_state_play_trigger);   // as a dialogue ends
        zox_setv(player, PlayerStateDirty, zox_dirty_trigger);
        zox_add(player, Dirty);
    }
}

// a player's Escape this frame, from any of its keyboards
static inline byte chest_player_escaped(ecs* world, entity player) {
    entity keyboards[zox_children_capacity];
    const uint count = zox_get_children_by_id(world, player, keyboards, zox_children_capacity, zox_id(Keyboard));
    byte escape = 0;
    for (uint i = 0; i < count; i++) {
        escape |= !zox_has(keyboards[i], Disabled) && keyboard_key_pressed(world, keyboards[i], zox_key_escape);
    }
    return escape;
}
