// tst: sword_off, a sword taken off the back stays where it's put (eve/wield.c, equipment's TakenOff)
//  - bare: weapon kinds with a skill, a character with a body of a back slot, an action bar and an inventory, a player's
//    mouse, the slots' icons clicked by their windows' own events
//  - given: worn on the back, its skill on the bar, the open gear window's icon shows it
//  - taken off and dropped on the bar, the inventory, the bar again: still there, the back empty
//  - put on the back by hand it's worn, taken off while drawn its slot isn't drawn any more
//  - another given then is worn; one with another skill swapped in by hand: its skill goes on the bar, once
//  - two of a kind take two slots: dropped on each other they change places, a third given takes its own
#define zox_tst_so_bar 4
#define zox_tst_so_bag 2
static int zox_tst_so_step;
static byte zox_tst_so_wait;
static entity zox_tst_so_character, zox_tst_so_player, zox_tst_so_mouse, zox_tst_so_kind, zox_tst_so_other, zox_tst_so_sword,
    zox_tst_so_actionbar, zox_tst_so_inventory, zox_tst_so_back, zox_tst_so_bars[zox_tst_so_bar], zox_tst_so_bags[zox_tst_so_bag];

// a slot's icon, as its window has it
static entity zox_tst_so_icon(ecs* world, entity slot) {
    const entity frame = zox_new();
    const entity icon = zox_new();
    zox_set_parent(world, icon, frame);
    zox_add(icon, SlotUser);
    zox_add(icon, Icon);
    zox_set_link(world, icon, SlotLink, slot);
    return icon;
}

static entity zox_tst_so_sword_kind(ecs* world, const char* name, entity skill) {
    const entity e = spawn_realm_item2(world, prefab_item_stackable, name);
    zox_add(e, EquipItem);
    zox_setv(e, SlotType, zox_slot_back);
    zox_link(world, e, WieldSkill, skill);
    return e;
}

static void zox_tst_so_spawn(ecs* world) {
    zox_tst_so_kind = zox_tst_so_sword_kind(world, "fixture sword", prefab_skill_melee);
    zox_tst_so_other = zox_tst_so_sword_kind(world, "fixture spear", prefab_skill_shoot);
    const entity character = zox_tst_so_character = zox_new();
    zox_setv(character, BodyDirty, 0);
    zox_setv(character, ActiveAction, 0);
    zox_setv(character, ActiveActionDirty, 0);
    const entity body = zox_new();
    zox_add(body, Body);
    zox_set_parent(world, body, character);
    const entity back = zox_new();
    zox_add(back, Slot);
    zox_add(back, EquipSlot);
    zox_add(back, BackSlot);
    zox_setv(back, SlotType, zox_slot_back);
    zox_set_parent(world, back, body);
    zox_tst_so_back = zox_tst_so_icon(world, back);
    zox_tst_so_actionbar = spawn_slots(world, character, zox_tst_so_bar);
    zox_add(zox_tst_so_actionbar, Actionbar);
    zox_tst_so_inventory = spawn_slots(world, character, zox_tst_so_bag);
    zox_add(zox_tst_so_inventory, Inventory);
    entity slots[zox_children_capacity];
    zox_get_children_by_id(world, zox_tst_so_actionbar, slots, zox_children_capacity, zox_id(Slot));
    for (byte i = 0; i < zox_tst_so_bar; i++) {
        zox_tst_so_bars[zox_getv(slots[i], ChildIndex)] = zox_tst_so_icon(world, slots[i]);
    }
    zox_get_children_by_id(world, zox_tst_so_inventory, slots, zox_children_capacity, zox_id(Slot));
    for (byte i = 0; i < zox_tst_so_bag; i++) {
        zox_tst_so_bags[zox_getv(slots[i], ChildIndex)] = zox_tst_so_icon(world, slots[i]);
    }
    zox_tst_so_player = zox_new();
    zox_setv(zox_tst_so_player, DeviceMode, zox_device_mode_keyboardmouse);
    zox_setv(zox_tst_so_player, PlayerState, zox_player_state_paused);
    const entity canvas = zox_new();
    zox_set_link(world, zox_tst_so_player, CanvasLink, canvas);
    zox_tst_so_mouse = zox_new();
    zox_add(zox_tst_so_mouse, DataMouse);
    zox_set_parent(world, zox_tst_so_mouse, canvas);
}

static inline entity zox_tst_so_held(ecs* world, entity icon) {
    return zox_get_link(world, zox_get_link(world, icon, SlotLink), DataLink);
}

static byte zox_tst_so_is_sword(ecs* world, entity item) {
    return zox_valid(item) && zox_get_prefab(world, item) == zox_tst_so_kind;
}

// the bar's slots holding a skill
static byte zox_tst_so_skills(ecs* world, entity skill) {
    byte count = 0;
    for (byte i = 0; i < zox_tst_so_bar; i++) {
        const entity held = zox_tst_so_held(world, zox_tst_so_bars[i]);
        count += zox_valid(held) && zox_get_prefab(world, held) == skill;
    }
    return count;
}

// an icon clicked, as its window does (the gear's, the action bar's, the inventory's)
static void zox_tst_so_click(ecs* world, entity icon) {
    const ClickEventData event = { .clicker = zox_tst_so_player, .clicked = icon };
    const entity manager = zox_get_parent(world, zox_get_link(world, icon, SlotLink));
    if (icon == zox_tst_so_back) {
        data_ui_equipment_event(world, event);
    } else if (manager == zox_tst_so_actionbar) {
        data_ui_action_event(world, event);
    } else {
        data_ui_item_event(world, event);
    }
}

static void zox_tst_so_move(ecs* world, entity from, entity to) {
    zox_tst_so_click(world, from);
    zox_tst_so_click(world, to);
}

// taken off, the sword's where it was put
static void zox_tst_so_stays(ecs* world, entity icon, const char* what) {
    zox_tst_check(!zox_tst_so_held(world, zox_tst_so_back), "%s, the sword went back on the back", what);
    zox_tst_check(zox_tst_so_held(world, icon) == zox_tst_so_sword, "%s, the sword isn't there", what);
}

static byte zox_tst_sword_off_ready(ecs* world) {
    // some frames between clicks, as a player's: the events and the icons catch up
    if (zox_tst_so_wait) {
        zox_tst_so_wait--;
        return 0;
    }
    zox_tst_so_wait = 5;
    zox_tst_progress(zox_tst_so_step);
    const entity sword = zox_tst_so_sword;
    switch (zox_tst_so_step++) {
        case 0:
            zox_tst_so_spawn(world);
            return 0;
        case 1:
            zox_tst_check(add_item_to_slot_manager(world, zox_tst_so_actionbar, zox_tst_so_character, zox_tst_so_kind, 1),
                "the sword wasn't given");
            return 0;
        case 2: {
            zox_tst_so_sword = zox_tst_so_held(world, zox_tst_so_back);
            zox_tst_check(zox_tst_so_is_sword(world, zox_tst_so_sword), "the sword given isn't worn on the back");
            const entity skill = zox_tst_so_held(world, zox_tst_so_bars[0]);
            zox_tst_check(zox_valid(skill) && zox_get_prefab(world, skill) == prefab_skill_melee, "its skill isn't on the bar");
            zox_tst_check(zox_get_link(world, zox_tst_so_back, DataLink) == zox_tst_so_sword,
                "the open gear window doesn't show the sword worn");
            zox_tst_so_move(world, zox_tst_so_back, zox_tst_so_bars[1]);
            return 0;
        }
        case 3:
            zox_tst_so_stays(world, zox_tst_so_bars[1], "dropped on the bar");
            zox_tst_so_move(world, zox_tst_so_bars[1], zox_tst_so_bags[0]);
            return 0;
        case 4:
            zox_tst_so_stays(world, zox_tst_so_bags[0], "moved to the inventory");
            zox_tst_so_move(world, zox_tst_so_bags[0], zox_tst_so_bars[1]);
            return 0;
        case 5:
            zox_tst_so_stays(world, zox_tst_so_bars[1], "moved back to the bar");
            zox_tst_so_move(world, zox_tst_so_bars[1], zox_tst_so_back);
            return 0;
        case 6:
            zox_tst_check(zox_tst_so_held(world, zox_tst_so_back) == sword, "put on the back by hand, it isn't worn");
            zox_add(zox_get_link(world, zox_tst_so_back, SlotLink), SlotDrawn);    // out in the hand as it's taken off
            zox_tst_so_move(world, zox_tst_so_back, zox_tst_so_bags[0]);
            return 0;
        case 7:
            zox_tst_so_stays(world, zox_tst_so_bags[0], "taken off while drawn");
            zox_tst_check(!zox_has(zox_get_link(world, zox_tst_so_back, SlotLink), SlotDrawn),
                "taken off while drawn, its empty slot is still drawn");
            add_item_to_slot_manager(world, zox_tst_so_actionbar, zox_tst_so_character, zox_tst_so_kind, 1);
            add_item_to_slot_manager(world, zox_tst_so_inventory, zox_tst_so_character, zox_tst_so_other, 1);
            return 0;
        case 8:
            zox_tst_check(zox_tst_so_is_sword(world, zox_tst_so_held(world, zox_tst_so_back)), "another sword given wasn't worn");
            zox_tst_check(zox_tst_so_skills(world, prefab_skill_melee) == 1, "the swords' skill is on the bar [%i] times",
                zox_tst_so_skills(world, prefab_skill_melee));
            zox_tst_so_move(world, zox_tst_so_bags[1], zox_tst_so_back);
            return 0;
        case 9: {
            const entity worn = zox_tst_so_held(world, zox_tst_so_back);
            zox_tst_check(zox_valid(worn) && zox_get_prefab(world, worn) == zox_tst_so_other,
                "the other weapon put on the back isn't worn");
            zox_tst_check(zox_tst_so_skills(world, prefab_skill_shoot) == 1,
                "a weapon put on the back by hand, its skill is on the bar [%i] times", zox_tst_so_skills(world, prefab_skill_shoot));
            // the sword it changed places with, on the mouse, dropped on the first; another given
            zox_tst_so_click(world, zox_tst_so_bags[0]);
            add_item_to_slot_manager(world, zox_tst_so_inventory, zox_tst_so_character, zox_tst_so_kind, 1);
            return 0;
        }
        default: {
            const entity held = zox_tst_so_held(world, zox_tst_so_bags[0]);
            const entity given = zox_tst_so_held(world, zox_tst_so_bags[1]);
            zox_tst_check(zox_get_link(world, zox_tst_so_mouse, DataLink) == sword && zox_tst_so_is_sword(world, held),
                "two swords of a kind stacked, they didn't change places");
            zox_tst_check(zox_tst_so_is_sword(world, given), "a sword given didn't take a slot of its own");
            zox_tst_check(zox_valid(held) && !add_one_item(world, held, given), "a right click stacked two swords");
            return 1;
        }
    }
}

void zox_tsts_sword_off(ecs* world) {
    (void) world;
    zox_tst_add("sword_off", zox_tst_sword_off_ready, NULL, 10);
    zox_tst_set_setup("sword_off", NULL, 1);
}
