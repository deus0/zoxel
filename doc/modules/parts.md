# Parts

Parts owns body parts, gear, their attachment slots, body combination, and the shared Parts window. Equipment is code within
Parts, not a separate ECS module. See [body_equips.md](../features/body_equips.md) for models, anchors, gear generation, and visual tests.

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

Attaching or reattaching a part instantiates the child slot definitions supplied by its item. Removing the part removes
that child slot subtree. A removed bicep therefore removes the forearm/hand attachment path and prevents a forearm being
placed there; reattaching it recreates those sockets from the definition, never by reusing deleted entity IDs.
Slots are not a fixed humanoid list: hips can provide a tail slot, a quadruped can provide four leg branches, and future
parts can define other combinations. The initial character builder owns the initial tree; item observers handle later
changes. Attachment identity is type, side and anchor, with matching children reused. Slots link their icons through
many-target `ElementLinks`, so several UIs can represent one part and Flecs removes those links on destruction.

Side-specific definitions instantiate only on a matching limb. This preserves left/right slot types and signed offsets
without requiring separate models. Empty gear slots retain their definition and friendly tooltip after an item is removed.

## Parts UI

Body is the first tab and Gear the second. Body lists installed parts only: an empty body socket is not a phantom limb.
Gear retains empty equipment slots so users know where to place items. Empty slots use the shared data-icon tooltip path,
so mouse, touch, and navigator selection all show the same placement guidance. Removing a bicep and hand from the complete
17-part fixture leaves 14 installed parts, both while the window refreshes and after closing and reopening it.

Slot positions come from each slot's `PartPosition` / `PartSize`, with bones and slot ancestors as fallbacks. The layout
rotates those 3D centres by its view-angle argument (front view is 0), projects to x/y, scales uniformly and orders slots by
hierarchy depth. Overlapping slots move equally in opposite directions, then the whole layout is centred; no fixed body shape
or mirror constraint is used. Optional `PartSide` mirrors the icon's x scale to match the part model, without constraining its
position. Shared freeform scrolling provides horizontal and vertical overflow, with `ListMargins` retained at both extremes.
Body slots have depth-shaded parent/child lines between frame edges; Gear has none. `parts_tabs` and `body_views` capture the
complete humanoid's real positions and both tabs; `body_views` also drags the vertical handle to its bottom through the pointer.

## Focused tests

- `part_slot_definitions`: item-owned definitions, side filtering, inherited attachment data, accepted-part links,
  child-slot removal, and recreation on reattachment.
- `parts_slot_layout`: view-angle projection, symmetric collision relaxation, and non-overlapping placement.
- `parts_tabs`: one Parts taskbar registration, Body-first selection, 17 installed parts, overflow, two empty gear slots,
  the empty Hat tooltip, and 14 installed parts after removing a hand and bicep, both refreshed and reopened.
- `body_views`: the generated character's real Body/Gear data, feet, mirrored icons, no cooldown overlays, Body connectors,
  hidden-page line visibility, proportional scrollbar readiness and a real drag to the vertical scroll limit.
  `bsh/tools/body_parts.sh` saves the body/UI comparison.
- `slot_type_validation`: typed attachment validation after the Parts/Equipment module merge.
