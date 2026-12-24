# Pickups

Dropped items in the world: how they come to be (a character's death, a broken or smashed block), how they move as a
body (pop out, fall, turn, settle by physics) and how they pass to whoever takes them. It uses physics, transforms,
colliders and the chunk/block data of what dropped.

A pickup prefab is a sphere collider whose `OverlapEvent` is `on_overlap_pickup` (`src/pickups/pre`): a `PickUpperer`
that overlaps one past its `PickupTime` starts the take — the pickup stops being a body (`pickup_body_stop`), lerps to
the picker and `pickup_ending` adds it to their actionbar or inventory, then tags the picker `PickupTaken`.

## Components
The module has no com/ folder; its components are declared in `src/pickups/_.c`.

| Name | What it holds |
|---|---|
| `Pickup` | tag: a dropped item in the world, on the pickup prefab |
| `PickUpperer` | tag: on whoever can take pickups |
| `PickupTaken` | tag: an event, added to the taker when a pickup is taken, removed at the merge by `pickup_taken_event` |
| `PickupItemLink` | link: the item just taken, on its taker |
| `PickedUp` | state: the pickup's state, `pickup_state_none/trigger/pickup/end` (`dat/pickup_states.c`) |
| `PickupTime` | double: when it can be picked up from, 0 at once |

## Systems and events
Registered in `src/pickups/sys/_.c`.

| Name | File | What it does |
|---|---|---|
| `character_item_drop_system` | `sys/drops.c` | drops a character's items into the world as pickups; its body parts rarely (a roll), its gear and inventory always |
| `terrain_item_drop_system` | `sys/drops.c` | a voxel removed from a chunk drops its block item, or a smashable block's rolled entries (`drop_entries`); flowing water's edits drop nothing |
| `pickup_sound_system` | `sys/sounds.c` | on a taken pickup: a coin clinks by its metal (`ByteValue`), anything else plays "pickup2" |
| `pickup_taken_event` | `fun/collision.c` | an observer on `PickupTaken`: removes the tag at the merge |

## Functions others use
None: every function in `fun/` is used only inside the module. The way in is `ins/`: `spawn_item_world` and
`spawn_item_world_from_meta` (`ins/pickup.c`) spawn a world item, and `spawn_item_world_from_meta` is used by
`src/quests/fun/reward.c`.

## Tests
- `coin_drop` (`tst/drop.c`): a dropped coin is a body — it pops, falls turning, bounces, settles on the ground; picked
  up it lands in the inventory and clinks by its metal's pitch
- `pickup_count_timing` (`tst/timing.c`): the inventory quantity changes only after the world item reaches the player
- `pickup_delay` (`tst/timing.c`): a freshly spawned world item is not pickable until its `PickupTime` passes
- `pickup_taken` (`tst/pickup_taken.c`): a taken pickup tells its taker — one `PickupTaken` edge per pickup, the
  taker's `PickupItemLink` reads the item, the tag is removed at the merge so taking again fires again
- `dropped_vox_item` (`tst/vox_item.c`): a dropped vox item's mesh is its model's cloned (`MeshCloneLink`), the same
  path as an item in a hand, and it draws