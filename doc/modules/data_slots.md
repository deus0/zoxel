# Data slots and interactions

Status: implemented for the current datagrid flow. Arbitrary entity data no longer requires Items to depend on
Actions, Skills, Equipment or Parts. A future prefab-policy generalization is noted below.

## Current flow

- UI interaction turns a press into `Click` or `RightClick`, with `Clicker` identifying the player
  (`ui/interaction/fun/_.c`). Click events are tags whose cleanup is deferred until observers have seen them.
- `button_click_event_event` already invokes an icon's `ClickEvent` callback when `Click` is added
  (`ui/interaction/sys/click_event.c`).
- A data icon has `DataUI`, `SlotUser`, a `SlotLink` to its slot and usually a `DataLink` to the slot's data
  (`huds/ins/datagrid3.c`). The data is an entity, not necessarily an item.
- The player's `DataMouse` icon holds the data being moved (`ui/containers/fun/_.c`). It may be on the player's own
  canvas or the shared pause canvas.
- What's held as its player leaves their game menus goes back to where it was picked up (`DataHeldFrom`,
  `data_ui_return_held`, huds/eve/held.c), or a free slot beside it; from no slot (a pal's window), it's only put down
- `can_place_in_slot` currently compares `SlotType` when the slot has one; empty data is accepted and an invalid slot
  is rejected (`slots/fun/_.c`).
- UI's fallback observer handles icons without a custom callback (`ui/containers/sys/click.c`). Feature callbacks are
  assigned by the datagrid spawner when each icon is created; they cannot be installed by traversing deferred children.
- Items owns quantity stacking through `DataStack`, attached to item data when it is spawned (`items/ins/stack.c`).
  Items, Skills, Equipment, Parts and Actions validate or react in their own click callbacks, then delegate ordinary
  movement to UI's transfer helpers.
- Action activation already reads an arbitrary entity through the selected slot's `DataLink`
  (`actions/sys/select.c`). Action slots therefore must not become action-only or item-only slots.

## Rules to preserve

Acceptance, mobility and activation are separate:

- **Acceptance** controls what a slot can hold. Action frames accept any data. Other frames may restrict their type.
- **Mobility** controls whether data may leave a slot. A fixed entry can still be activated. Pickup permission belongs
  to the slot by default, since the same data may be movable elsewhere. An intrinsic restriction belongs on the data.
- **Activation** controls what a click does. Selecting an action must not implicitly pick up its data.
- Empty data cannot be picked up. Empty input can activate a slot only when that slot supports activation.
- A swap requires both slots to accept the incoming data, not only the clicked slot.
- Only data supporting quantities can stack or split. Other data uses an ordinary move or swap.
- Body-part parent/child constraints and equipment reactions remain owned by Parts and Equipment.

## Ownership

### UI interaction and containers

Keep input events and generic transfer operations in UI:

- Reuse `Click`, `RightClick`, `Clicker`, `ClickEvent`, `DataUI`, `DataMouse`, `SlotLink` and `DataLink`.
- Provide generic move, swap and pickup helpers that work with any entity. `can_place_in_slot` remains the basic
  `SlotType` check in Slots.
- Add an explicit pickup restriction such as `PickupDisabled` on a slot. Do not overload `Disabled` or
  `ClickDisabled`: those control the widget, not whether its data can leave.
- Generic transfer checks the restriction, validates both sides of a swap, updates the two `DataLink`s, and marks the
  affected slots and icons `DataDirty`. It does not mention items, skills, equipment or actions.

### Feature-owned callbacks

Use the existing `ClickEvent` callback on the data icon instead of a catch-all Items observer:

- The ordinary datagrid path installs the generic transfer callback.
- A feature installing a specialized callback delegates to the generic transfer helper after its own checks.
- **Actions** accepts any data. Its callback handles supported activation, then delegates only when the interaction is
  actually a move or pickup. It does not impose a data type.
- **Skills** checks `Skill` on skill frames before delegating.
- **Equipment** checks `EquipItem` on equipment frames before delegating.
- **Parts** checks `BodyPart` and the existing parent/child constraints before delegating.
- **Items** handles quantity-specific stacking, splitting and taking one. It does not validate or update other
  features.

This uses the existing callback dispatch, so no new event dispatcher, observer-order assumption or global
`InteractionHandled` flag is needed. Feature callbacks are installed by the module that creates the feature UI.

### Future data-driven slot prefabs

The current implementation passes each feature's `ClickEvent` through the existing datagrid spawner and sets it directly
on the returned icon handle. A further refactor can carry that policy on prefabs:

- `SlotType`, `PickupDisabled` and the default `ClickEvent` live on the slot or data-icon prefab as appropriate.
- Datagrid spawning copies or inherits those policies rather than giving every icon the same unconditional behavior.
- A feature changes behavior by supplying a prefab with its acceptance or activation callback, not by copying the
  transfer pipeline.
- Quantity-bearing item slot prefabs select the Items stacking/splitting callbacks. Action slot prefabs keep acceptance
  unrestricted and supply only their activation behavior.

UI still owns the complete transfer pipeline: reading the mouse data, checking both sides, moving or swapping,
preventing fixed pickups and marking results dirty. Feature modules supply small policy callbacks and reactions, not
their own copies of pickup, placement, swapping and cleanup code. If a callback needs an ordinary transfer, it calls one
shared UI helper rather than reimplementing it.

`Quantity` does not need to move into UI for this design; item-slot callbacks own quantity operations. Core already has
the generic byte `Count`, so moving `Quantity` there would duplicate a concept. A future `Quantity`/`Count` unification
should be a separate, deliberate refactor rather than part of the interaction decoupling.

### Reactions after a transfer

Equipment and Parts react to their own slots becoming dirty or changing links. UI transfer code never calls
`on_frame_updated_equipment` directly. Existing `DataDirty` propagation and `on_unlink_DataLink` already provide the
shared notification path; any missing link-change notification should be fixed there once, not in each feature.

Right-click quantity operations can remain in Items because they apply only to quantity-bearing data. They still use
the same pickup and acceptance rules as a left-click transfer.

## Regression coverage

Test each layer beside its owner:

- UI: move and swap arbitrary entity types, reject a fixed-slot pickup while allowing activation, reject a swap when
  either side refuses its incoming data, and preserve empty-slot behavior.
- Actions: activate item, skill and other entity data alike; activation alone does not move data; a fixed action stays
  fixed.
- Items: stack and split only compatible quantity-bearing data, with a non-stackable antithesis.
- Skills, Equipment and Parts: one minimal accepted/rejected fixture each, plus the post-transfer reaction.

These need bare players, canvases, slots and data entities, not a generated game world.

## Implemented verification

- Generic UI transfer passes 17 checks; action activation and arbitrary-data movement pass 5 checks.
- The existing full-app interactions pass: `navigator_inventory` 19 checks, `touch_actions` 5 checks and
  `window_toggle` 7 checks.
- Items passes its isolated boundary, build and 2-test suite. Skills passes its isolated boundary, build and aura test.
- Block-break damage, dispatch and streaming tests now live beside Vodes' queue and health systems; their full-app
  regressions pass 5, 10 and 7 checks respectively.
