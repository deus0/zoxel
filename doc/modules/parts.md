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

## Builds

A body's `BodyBuild` (muscle x, fat y, 0 to 1) is set once by `character_body_spawn_system` from its `Seed`, in its kind's
`BodyBuildRange` (the game's data) or any build, and is `Saved`. A realm's chest, hips and limbs have one model per build
in their model group (`part_builds_spawn`, fun/build.c; the game's 5: average first, lean, muscular, fat, both): one
graph per part, its lobes create shape nodes placed and sized by graph variables (`at0`, `lobe0` on), each model's run
setting its own from the part's shape (`limb_lobes`, `hips_lobes`, `chest_lobes`, with the part's weight: how much muscle
and fat show on it). A part's blueprint is `body_build_reach` (1.4) times its average width; its lobes start at 0 across,
so its bounds are its voxels'. The group holds its first model's build. `body_combine_system` places each part's model
nearest the body's build (`part_build_model`) and waits for all of a part's builds to generate. A shirt has a model
a build too (`gear_builds_spawn`: a blueprint each, fitted to its build alone by `chest_fit_boxes`), the body wearing
its build's at its own size (`combine_fitted`); one fitted round every build was the fattest's on a lean body, its
sides out by the hanging arms, their bones moving the torso. Clothes without builds are stretched across with the
part they cover: its vox's width and depth over its group's first's (chunks3's `combine_over_size`). Heights don't
change. The combine (chunks3's `combine_vox_system`) unpacks each part once (`octree_fill_grid`), places
into a grid and builds the body's voxels and bones once (`octree_from_grid`). Clothes voxels take their bones by
growing the body's parts through the cloth and its hollow inside the clothes' `MaskOctree`, a cellular automaton a layer
at a time, only the unset read each layer (doc/features/skeletons.md): so a garment's bones follow its mask's shape. At Block
Res 4 cloth is a voxel thick, a side and a sleeve can be one wall: posed models (arms out) for those. Tests: `body_builds` (a limb's builds, clearly thinner to broader,
the nearest picked), `town_guards` (a guard's build), the `build_views` dev tool (a row of villagers across builds, front
and side).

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
