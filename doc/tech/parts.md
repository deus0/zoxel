# Parts

Parts owns body parts, gear, their attachment slots, body combination, and the shared Parts window. Equipment is code within
Parts, not a separate ECS module. See [body_equips.md](body_equips.md) for models, anchors, gear generation, and visual tests.

## Ownership

A part or gear item is the authoritative attachment definition:

- `BodyPart` or `EquipItem` says whether the item is a body part or gear. `BodyItem` was a duplicate UI filter and is gone;
  `BodyModel` remains on a model group, not an item.
- `SlotType`, `SlotAnchor`, and `PartOffset` describe how that item attaches.
- Item children tagged `PartSlot` define slots the item provides. Each has its accepted `PartDefinitionLink`, anchor,
  offset, body/gear slot tag, and optional `PartSide` (`part_side_left`, `part_side_right`, or `part_side_any`).
- A user item reaches its realm definition through Flecs `IsA`; model and attachment data are not copied into every user item.

A runtime slot instantiates its item-owned definition. `DataLink` points to its equipped item. The slot, not the shared
item definition, owns calculated `PartPosition`, `PartSize`, and `PartIndex`: these are per-character results of body
combination. Do not copy a parent bone's position onto a slot or mesh merely to avoid traversal.

## Dynamic bodies

Attaching a part instantiates the child slot definitions supplied by its item. Removing the part removes that child slot
subtree. A removed bicep therefore removes the forearm/hand attachment path and prevents a forearm being placed there.
Slots are not a fixed humanoid list: hips can provide a tail slot, a quadruped can provide four leg branches, and future
parts can define other combinations.

Side-specific definitions instantiate only on a matching limb. This preserves left/right slot types and signed offsets
without requiring separate models. Empty gear slots retain their definition and friendly tooltip after an item is removed.

## Parts UI

Body is the first tab and Gear the second. Each tab shows all of its own slots, including empty gear slots. Empty slots use
the shared data-icon tooltip path, so mouse, touch, and navigator selection all show the same placement guidance.

Slot cells use the body's skeleton where available. Bone centres are projected to a 2D body plane; missing or empty parts
use their nearest slot ancestor's bone and anchor direction. Slots are placed incrementally at the nearest unused cell,
more top/left positions first, with entity order as a stable tie-breaker. Grid layout honors each frame's `ChildIndex`.

## Focused tests

- `part_slot_definitions`: item-owned definitions, side filtering, inherited attachment data, accepted-part links, and
  child-slot removal.
- `parts_slot_layout`: bone-position mapping, nearest-free placement, and an empty left slot beside its parent.
- `parts_tabs`: Body-first selection, 15 body slots, two empty gear slots, and the empty Hat tooltip.
- `slot_type_validation`: typed attachment validation after the Parts/Equipment module merge.
