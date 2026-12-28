// tst: chest_open, the player opens a chest, takes an item, shuts it (vodes/chests), on the test level (its player,
//  camera and canvas), block voxes on
//  - a chest placed (turned a quarter, its front +x) with ground under it near the player: its block vox its one
//    model whole, turned as its block data says, no parts yet
//  - chest_use, as a right click on it: a "Chest" window (ChestWindow) and the inventory's up, its contents holding
//    its loot (its group's, each the contents'), its block's active bit on (looted), the player looting (its mouse
//    let go, its controls off); its whole hidden, its two parts (copies of its model, cut) shown in its place, its lid
//    swung open, posed as chest_lid_pose says, its front edge up, lit as its body
//  - an item moved from its slot to the player's inventory's: next frame it's the character's (it was the
//    contents': the antithesis, a moved slot link alone leaves it to go with the chunk)
//  - its window closed: the lid swings shut, its whole shown again, its parts hidden, the player playing again (its mouse taken, its controls back), the
//    taken item still the character's
//  - opened again: the same contents, no loot rolled again (one item fewer), shut again
//  - run: bash bsh/tst.sh chest_open
#define zox_tst_chest_direction 1
#define zox_tst_chest_loot 2
static byte zox_tst_chest_stage = 0;
static int zox_tst_chest_frames = 0;
static int3 zox_tst_chest_base;
static entity zox_tst_chest_contents, zox_tst_chest_item, zox_tst_chest_item_owner_before;
static int zox_tst_chest_items_first;

// the test level, with block voxes (a chest's lid is one; the level turns them off)
void zox_tst_chest_open_setup() {
    zox_tst_level_setup();
    zox_disable_vodes = 0;
}

// a block placed (its tag, its turn) with ground under it and before it, in air near the character (3 blocks clear in
//  front for a player to stand in), 0 if there's no such air in its chunk column yet
static inline byte zox_tst_vode_place(ecs* world, entity character, entity tag, byte direction, int3* placed) {
    const entity terrain = zox_get_link(world, character, TerrainLink);
    const entity realm = zox_get_link(world, character, RealmLink);
    const int length = octree_size(zox_getv(terrain, NodeDepth));
    const int3 chunk = real_position_to_chunk_position(zox_getv(character, Position3D), length, zox_getv(terrain, BlockScale));
    for (int y = 0; y < length * 2 - 4; y++) {
        const int3 base = { chunk.x * length + 6, chunk.y * length + y, chunk.z * length + 8 };
        int solid = 0;
        for (int x = -3; x <= 3; x++) for (int h = 0; h < 3; h++) for (int z = -3; z <= 3; z++) {
            solid += terrain_voxel_at(world, terrain, (int3) { base.x + x, base.y + h, base.z + z }) != 0;
        }
        if (solid) {
            continue;
        }
        const byte value = zox_getv(zox_tst_fplace_block(world, realm, tag), BlockIndex);
        zox_tst_check(zox_tst_place_supported(world, terrain, realm, base, value, direction), "the block wasn't placed");
        // a floor two blocks before it (zox_tst_chest_stand), 3 by 3: with none they fall out of its reach and its window shuts
        const byte ground = zox_tst_ground_voxel(world, realm);
        const int3 front = block_direction_offset(direction, (int3) { 0, 0, 2 });
        for (int x = -1; x <= 1; x++) for (int z = -1; z <= 1; z++) {
            zox_tst_place_supported(world, terrain, realm, (int3) { base.x + front.x + x, base.y - 1, base.z + front.z + z }, ground, 0);
        }
        *placed = base;
        return 1;
    }
    return 0;
}

static inline byte zox_tst_chest_place(ecs* world, entity character, int3* placed) {
    return zox_tst_vode_place(world, character, zox_id(BlockChest), zox_tst_chest_direction, placed);
}

// the character stood in front of the chest at base, its distance off, still, facing it
static inline void zox_tst_chest_stand(ecs* world, entity character, int3 base, float distance) {
    const float block = zox_getv(zox_get_link(world, character, TerrainLink), BlockScale);
    const int3 front = block_direction_offset(zox_tst_chest_direction, (int3) { 0, 0, 1 });
    const float3 bounds = zox_getv(character, Bounds3D);
    zox_setv(character, Position3D, ((float3) { (base.x + 0.5f + front.x * distance) * block, base.y * block + bounds.y,
        (base.z + 0.5f + front.z * distance) * block }));
    zox_setv(character, Velocity3D, float3_zero);
    zox_setv(character, Rotation3D, camera_look_at(float3_zero, (float3) { front.x, 0, front.z }));   // its +z, its camera's look, at it
}

static inline int zox_tst_chest_items(ecs* world, entity contents) {
    const entity slots = zox_valid(contents) ? zox_get_link(world, contents, ChestSlotsLink) : 0;
    entity found[zox_children_capacity];
    const uint count = zox_valid(slots) ? zox_get_children_by_id(world, slots, found, zox_children_capacity, zox_id(Slot)) : 0;
    int items = 0;
    for (uint i = 0; i < count; i++) {
        items += zox_valid(zox_get_link(world, found[i], DataLink));
    }
    return items;
}

static inline byte zox_tst_chest_mouse_lock(ecs* world, entity player) {
    const entity mouse = zox_get_child_by_id(world, player, zox_id(Mouse));
    return zox_valid(mouse) ? zox_getv(mouse, MouseLock) : 255;
}

byte zox_tst_chest_open_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    const entity player = zox_get_link(world, character, PlayerLink);
    const entity terrain = zox_get_link(world, character, TerrainLink);
    zox_tst_chest_frames++;
    zox_tst_progress(zox_tst_chest_stage * 1000 + zox_tst_chest_frames);
    if (zox_tst_chest_stage == 0) {
        zox_tst_waiting = "air for a chest";
        if (!zox_tst_chest_place(world, character, &zox_tst_chest_base)) {
            return zox_tst_chest_frames > 600;
        }
        zox_tst_chest_stage = 1;
        zox_tst_chest_frames = 0;
        return 0;
    }
    const entity vox = terrain_vode_at(world, terrain, zox_tst_chest_base);
    if (zox_tst_chest_stage == 1) {
        zox_tst_waiting = "the chest placed, its block vox spawned";
        if (!zox_valid(vox) || !zox_has(vox, ChestRestRotation)) {
            return zox_tst_chest_frames > 600;
        }
        const float4 turn = block_direction_rotation(zox_tst_chest_direction);
        const byte data = terrain_block_data_at(world, terrain, zox_tst_chest_base);
        zox_tst_check(block_data_direction(data) == zox_tst_chest_direction, "placement stored the wrong direction: [%i]", data);
        const float4 at = zox_getv(vox, ChestRestRotation);
        zox_tst_check(fabsf(float4_dot(turn, at)) > 0.999f, "the lid's rest turn differs from the block direction: [%.2f %.2f %.2f %.2f]",
            at.x, at.y, at.z, at.w);
        zox_tst_check(!zox_has(vox, Invisible) && !zox_valid(zox_get_link(world, vox, ChestLidLink)),
            "shut, it isn't its one model whole: hidden [%i], parts [%i]", zox_has(vox, Invisible),
            zox_valid(zox_get_link(world, vox, ChestLidLink)));
        // two things to find in it, and not looted yet, as one its world has: one placed is
        const entity realm = zox_get_link(world, character, RealmLink), food = zox_get_child_by_id(world, realm, zox_id(ItemConsumable));
        const entity loot = spawn_loot_group(world, realm, "fixture chest");
        for (byte i = 0; i < zox_tst_chest_loot; i++) {
            spawn_loot(world, loot, food, 100, 1);
        }
        zox_set_link(world, vox, LootLink, loot);
        block_toggle(world, terrain, realm, zox_tst_chest_base);
        // in front of it (its front: +z turned), two blocks off, as a player clicking it stands
        zox_tst_chest_stand(world, character, zox_tst_chest_base, 2);
        chest_use(world, character, zox_tst_chest_base);
        zox_tst_chest_stage = 2;
        zox_tst_chest_frames = 0;
        return 0;
    }
    if (zox_tst_chest_stage == 2) {
        zox_tst_waiting = "the chest open, its lid swung";
        const entity window = zox_get_link(world, player, ChestWindowLink);
        if (!zox_valid(window) || !zox_valid(vox) || zox_getv(vox, ChestSwing) < 1) {
            return zox_tst_chest_frames > 600;
        }
        const entity canvas = zox_get_link(world, player, CanvasLink);
        zox_tst_check(zox_has(window, ChestWindow), "the chest's window isn't a ChestWindow");
        zox_tst_check(zox_valid(zox_get_child_by_id(world, canvas, zox_id(MenuItems))), "the inventory's window didn't open with it");
        zox_tst_chest_contents = zox_get_link(world, window, ChestContentsLink);
        zox_tst_chest_items_first = zox_tst_chest_items(world, zox_tst_chest_contents);
        zox_tst_check(zox_tst_chest_items_first == zox_tst_chest_loot,
            "its contents hold [%i] items, not its loot's [%i]", zox_tst_chest_items_first, zox_tst_chest_loot);
        zox_tst_check(terrain_active_at(world, terrain, zox_tst_chest_base), "its block isn't marked looted");
        zox_tst_check(zox_getv(player, PlayerState) == zox_player_state_looting && !zox_tst_chest_mouse_lock(world, player) &&
            zox_has(character, DisableMovement), "open, the player isn't looting: state [%i] mouse lock [%i] movement off [%i]",
            zox_getv(player, PlayerState), zox_tst_chest_mouse_lock(world, player), zox_has(character, DisableMovement));
        // its whole hidden, its parts shown; its lid posed open, its front edge up
        const entity lid = zox_get_link(world, vox, ChestLidLink);
        const entity body = zox_get_link(world, vox, ChestBodyLink);
        zox_tst_check(zox_has(vox, Invisible) && !zox_has(lid, Invisible) && !zox_has(body, Invisible) &&
            zox_getv(lid, ChestPartMasked) && zox_getv(body, ChestPartMasked), "open, its parts don't stand in for it: whole hidden [%i] lid shown [%i] body shown [%i]",
            zox_has(vox, Invisible), !zox_has(lid, Invisible), !zox_has(body, Invisible));
        zox_tst_check(zox_get_link(world, lid, CloneVoxLink) == zox_get_link(world, zox_get_link(world, vox, BlockLink), ModelLink) &&
            zox_get_link(world, body, CloneVoxLink) == zox_get_link(world, lid, CloneVoxLink), "its parts aren't copies of its one model");
        float3 expected;
        float4 rotation;
        chest_lid_pose(zox_getv(vox, ChestRestPosition), zox_getv(vox, ChestRestRotation), zox_getv(vox, ChestScale), 1, &expected, &rotation);
        zox_tst_check(float3_distance(zox_getv(lid, Position3D), expected) < 0.001f, "its lid isn't posed open");
        const float3 up = float4_rotate_float3(zox_getv(lid, Rotation3D), (float3) { 0, 0, 1 });
        zox_tst_check(up.y > 0.8f, "its lid's front [%.2f] isn't swung up", up.y);
        zox_tst_check(zox_getv(lid, Brightness) == zox_getv(vox, Brightness) && zox_getv(lid, BlockBrightness) == zox_getv(vox, BlockBrightness),
            "its lid isn't lit as its body: [%.2f %.2f] to [%.2f %.2f]", zox_getv(lid, Brightness), zox_getv(lid, BlockBrightness),
            zox_getv(vox, Brightness), zox_getv(vox, BlockBrightness));
        // an item taken: its slot's link moved into the player's inventory
        const entity chest_slots = zox_get_link(world, zox_tst_chest_contents, ChestSlotsLink);
        const entity inventory = zox_get_child_by_id(world, character, zox_id(Inventory));
        const entity to = zox_valid(inventory) ? zox_get_empty_slot(world, inventory) : 0;
        entity found[zox_children_capacity];
        const uint count = zox_get_children_by_id(world, chest_slots, found, zox_children_capacity, zox_id(Slot));
        for (uint i = 0; i < count && !zox_tst_chest_item; i++) {
            const entity item = zox_get_link(world, found[i], DataLink);
            if (zox_valid(item) && zox_valid(to)) {
                zox_tst_chest_item = item;
                zox_tst_chest_item_owner_before = zox_get_parent(world, item);
                zox_set_link(world, found[i], DataLink, 0);
                zox_set_link(world, to, DataLink, item);
            }
        }
        zox_tst_check(zox_valid(zox_tst_chest_item), "no item to take, or no empty inventory slot");
        zox_tst_chest_stage = 3;
        zox_tst_chest_frames = 0;
        return 0;
    }
    if (zox_tst_chest_stage == 3) {
        if (zox_tst_chest_frames < 3) {
            return 0;
        }
        zox_tst_check(zox_tst_chest_item_owner_before == zox_tst_chest_contents, "its loot wasn't the contents' to begin with");
        zox_tst_check(zox_get_parent(world, zox_tst_chest_item) == character, "the taken item isn't the character's");
        ui_pop_out(world, zox_get_link(world, player, ChestWindowLink));    // its window closed
        zox_tst_chest_stage = 4;
        zox_tst_chest_frames = 0;
        return 0;
    }
    if (zox_tst_chest_stage == 4 || zox_tst_chest_stage == 6) {
        zox_tst_waiting = "the chest shut, the player playing";
        if (zox_valid(zox_get_link(world, player, ChestWindowLink)) || !zox_valid(vox) || zox_getv(vox, ChestSwing) > 0 ||
            zox_getv(player, PlayerState) != zox_player_state_playing) {
            return zox_tst_chest_frames > 600;
        }
        if (zox_tst_chest_stage == 6) {
            return 1;
        }
        const entity lid = zox_get_link(world, vox, ChestLidLink), body = zox_get_link(world, vox, ChestBodyLink);
        zox_tst_check(!zox_has(vox, Invisible) && zox_has(lid, Invisible) && zox_has(body, Invisible),
            "shut, it isn't whole again: whole hidden [%i] lid hidden [%i] body hidden [%i]", zox_has(vox, Invisible),
            zox_has(lid, Invisible), zox_has(body, Invisible));
        zox_tst_check(zox_tst_chest_mouse_lock(world, player) == 1, "shut, its mouse wasn't taken back");
        zox_tst_check(!zox_has(character, MovementLocks) || !(zox_getv(character, MovementLocks) & movement_lock_chest), "shut, its controls weren't given back");
        zox_tst_check(zox_valid(zox_tst_chest_item) && zox_get_parent(world, zox_tst_chest_item) == character,
            "the taken item didn't stay the character's");
        chest_use(world, character, zox_tst_chest_base);
        zox_tst_chest_stage = 5;
        zox_tst_chest_frames = 0;
        return 0;
    }
    if (zox_tst_chest_stage == 5) {
        zox_tst_waiting = "the chest open again";
        const entity window = zox_get_link(world, player, ChestWindowLink);
        if (!zox_valid(window)) {
            return zox_tst_chest_frames > 600;
        }
        const entity contents = zox_get_link(world, window, ChestContentsLink);
        const int items = zox_tst_chest_items(world, contents);
        zox_tst_check(contents == zox_tst_chest_contents && items == zox_tst_chest_items_first - 1,
            "opened again: other contents [%i] or [%i] items, [%i] expected (its loot rolled again)", contents != zox_tst_chest_contents,
            items, zox_tst_chest_items_first - 1);
        chest_close(world, player);
        zox_tst_chest_stage = 6;
        zox_tst_chest_frames = 0;
        return 0;
    }
    return 1;
}

void zox_tst_chest_open_check(ecs* world) {
    zox_tst_check(zox_tst_chest_stage == 6, "it stopped at stage [%i]", zox_tst_chest_stage);
}
