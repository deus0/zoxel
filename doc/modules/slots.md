# slots

An entity that holds one data each: a `Slot` is a child of a `SlotManager` and names the data it holds with a
`DataLink`, and its `SlotType` says which kind of data may go in it. The module has no systems: who fills and empties
slots is decided by others (parts, actions, items, ui, xr), it only holds the shape and the questions asked of it.

## Components

| Name | What it holds |
|---|---|
| `SlotManager` | a tag: the entity whose `Slot` children are the slots |
| `Slot` | a tag: this entity is a slot |
| `SlotUser` | a tag: no data |
| `SlotLink` | a non fragmenting link |
| `SlotType` | a byte: which kind of data fits, the kinds in sta/_.c (body parts and gear) |
| `SlotAnchor` | a byte |
| `DataDirty` | a tag, added on unlink of `DataLink`: the UI must refresh |
| `DataLink` | a non fragmenting link from a slot or a UI to its data (an item), saved by persistent ID |
| `DataUpdate` | a tag: no data |
| `PickupDisabled` | a tag: its data can activate or be viewed, but cannot leave through the UI |

## Systems and events

The module has no sys/ folder, no system is registered.

| Name | Where | What it does |
|---|---|---|
| `on_unlink_DataLink` | com/_.c, `zox_on_unlink` | when a `DataLink` is unlinked, replaced or deleted it adds `DataDirty` to its slot or UI |

## Functions others use

| Name | Used by outside src/slots |
|---|---|
| `can_place_in_slot` | gam/zoxel/characters/sys/equipment.c, src/actions/eve/wield.c, src/items/ui/sys/right_click.c, src/pals/tst/rules.c, src/parts/equipment/sys/character.c, src/parts/equipment/tst/body_views.c, src/ui/containers/fun/transfer.c |
| `is_slot_children_empty` | src/parts/ins/menu.c |
| `is_slot_parent_empty` | src/parts/ins/menu.c |
| `find_slot_type` | src/parts/equipment/tst/body_views.c, src/parts/ins/slots.c, src/parts/sys/character.c, src/xr/fun/ghost.c |
| `find_slot_type_index` | gam/zoxel/characters/sys/equipment.c, gam/zoxel/characters/tst/npc_clothes.c, src/parts/equipment/sys/character.c |
| `zox_print_slots` | src/items/tst/all.c, src/skills/tst/allskills.c |
| `zox_get_empty_slot_n` | gam/zoxel/tst/actions/zoxball_throw.c, src/actions/tst/give.c, src/parts/equipment/sys/character.c |
| `zox_get_empty_slot` | gam/zoxel/tst/actions (castbar, portal_walk, zoxball_throw), gam/zoxel/blocks/tst/vodes/chests.c, gam/zoxel/tst/xr/action_select.c, src/actions/eve/give.c, src/actions/sys/character.c, src/actions/tst/give.c, src/items/fun/slot_manager.c, src/npcs/sys/items.c, src/pals/fun/box.c |
| `zox_get_slot_by_data` | src/pals/tst/rules.c |
| `zox_get_empty_slots` | src/controllers/tst/split.c, src/items/tst/all.c, src/skills/tst/allskills.c |
| `slot_type_name` | src/items/ui/eve/icon.c, src/parts/equipment/pre/equip_slot.c, src/parts/equipment/tst/menu_tabs.c, src/parts/ins/slots.c, src/parts/pre/body_slot.c, src/parts/tst/slot_tooltip.c |

## Tests

- `slot_type_validation` (tst/types.c): typed slots accept only matching data, generic inventory slots accept any
