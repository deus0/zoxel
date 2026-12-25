# Items

What an item entity is: its tag, its stack count, where a block item's place is planned. The module also holds the
item graph's nodes and a slot manager function others call when an item is given. It brings in items_ui and consumables.

| Where | What |
|---|---|
| `src/items/com/` | the tags: `Item`, `ItemBlock`, `GenerateBlockItems` (a realm's blocks' items to make: its work), `ItemVox`, `ItemConsumable`, `Coin`, `Sword`, the graph nodes (`ItemSpawnVoxNode`, `ItemBakeNode`, `ItemSpawnNode`), `QuantityDirty`, `ItemLink` and `WieldSkill` links |
| `src/items/sys/` | block placement planning, a sword's swing, zero-quantity items going, the dirty tag coming off |
| `src/items/eve/` | a place swing's hit placing the block, a changed quantity telling the journal |
| `src/items/fun/` | stack counts and splitting, a user's item count and taking, multi-block placement, a slot manager |
| `src/items/tst/` | its tests, see below |

## Components
| Name | What it holds |
|---|---|
| `Item` | a tag: the entity is an item |
| `ItemBlock` | a tag: an item that places a block, linked by `BlockLink` |
| `GenerateBlockItems` | a tag: a realm's work of making its blocks' items |
| `ItemVox` | a tag: an item with a vox model |
| `ItemConsumable` | a tag: an item that is consumed |
| `Coin` | a tag: money, its value level a `ByteValue` (ins/coin.c) |
| `Sword` | a tag: a held blade of a metal, swung when used (sys/swing.c) |
| `ItemSpawnVoxNode`, `ItemBakeNode`, `ItemSpawnNode` | a consumable graph's nodes: pins as inputs and outputs (consumables/ins/graph.c) |
| `ItemOffset` | int3: where the item sits in its blueprint's voxels, held or worn |
| `ItemHeldSize` | float: held this wide, metres, whatever its model's voxels (a zoxball) |
| `Quantity` | byte: the stack count, saved in its owner's journal |
| `QuantityDirty` | a tag: the count changed in place, its journal hears of it |
| `ItemPlaceAim` | `BlockPlace`: terrain, realm, base cell, size, value, direction, data; planned at a block item's swing's start |
| `ItemLink`, `WieldSkill` | links: a new element linked to all uis; a weapon's skill, worn on the back |

## Systems and events
| Name | File | What it does |
|---|---|---|
| `item_activate_system` | sys/activate.c | an item used (Activate, its press): plans its block's place (aimed cell, turned to where its user looks) into `ItemPlaceAim` |
| `item_swing_system` | sys/swing.c | a `Sword` used: its user's swing starts (its animation, no hit of its own yet) |
| `quantity_zero_system` | eve/quantity_zero.c | an item with no quantity goes, unless the current swing is still using it |
| `quantity_dirty_system` | sys/state.c | takes `QuantityDirty` off |
| `item_quantity_saved_event` | eve/_.c | on a quantity's add: marks it modified so its journal hears (saves) |
| `on_place_hit` | eve/place.c | a place swing's hit mark: its block item places where its user aims now |

## Functions others use
| Name | Used by |
|---|---|
| `add_item_to_slot_manager` (fun/slot_manager.c) | src/actions/eve/give.c, src/pickups/fun/collision.c, src/quests (fun/reward.c, tst/collect.c, tst/reward_drop.c), src/controllers/tst/player_game_saves.c, gam/zoxel/tst/actions/*, gam/zoxel/tst/xr/actions.c |
| `count_user_items`, `take_user_items` (fun/_.c) | src/quests (eve/collect.c, fun/reward.c, tst/collect.c, tst/reward_drop.c) |
| `block_toggle` (fun/multi_block.c) | src/vodes/activations/sys.c, src/vodes/chests/fun/open.c, src/vodes/doors/fun/_.c |
| `multi_block_removed` (fun/multi_block.c) | src/pickups/sys/drops.c |
| `multi_block_fits` (fun/multi_block.c) | gam/zoxel/tst/actions/place_hit.c |
| `get_item_quantity` (fun/_.c) | src/controllers/tst/split.c |

## Tests
| Name | What it checks |
|---|---|
| `all_items`, `item_names` (tst/all_given.c) | the All Items cheat gives every realm item a slot; each held item is named as its realm item, not its entity's name with its id |
| `bite_hitch` (tst/bite_hitch.c) | a long frame doesn't skip a swing's marks: each fires once, in order |
| `block_data_queue` (tst/block_data_queue.c) | a voxel's block data goes in with it, is saved and read back, and is gone when air is queued there |
| `drink_sips` (tst/drink_sips.c) | a potion drunk a sip at a time: each sip restores its share, the last mark restores nothing |
| `furniture_place` (tst/furniture.c) | a bed and a door placed are bigger than a block, their meshes sitting on the block's bottom |
| `furniture_fillers` (tst/furniture_fillers.c) | a bed or door fills its box with a filler block; breaking either takes its base too |
| `ground_removed` (tst/ground_removed.c) | grass and a flower go, and drop their items, when the block under them does; a solid block on ground stays |
| `held_grip` (tst/held_grip.c) | a held item's size and grip: its voxels line up with the hand's, its grip's middle on the hand |
| `icon_tooltip` (tst/icon_tooltip.c) | an item icon's tooltip says how many of a stack, or the slot a piece of gear goes in |
| `item_graph` (tst/item_graph.c) | a cookie by the consumable item graph is the same as by the old route: same voxels, same baked texture |
| `item_sizes` (tst/item_sizes.c) | vox items held or dropped are as big as each other: model extent matches mesh extent |
| `item_names_case` (tst/names.c) | names lowercase in data, found in any case, shown capitalised |
| `quantity_zero_swing` (tst/quantity_zero.c) | the last held item survives its current swing, then goes; an unused zero stack goes at once |
| `vode_links_unload` (tst/vode_links.c) | a wide and a tall block vox across chunk edges unloaded and reloaded, their parts still found, no dangling links |
| `vode_links_stream` (tst/vode_links_stream.c) | the same across chunk edges in streamed land, the streamer leaves and comes back |
| `perf_vode_edits`, `vode_edits_stress` (tst/vode_edits_perf.c) | many block voxes placed and removed, their phases timed over rounds |
