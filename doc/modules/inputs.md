# Inputs

## Navigation and pointer modes

- `DeviceNavigator` marks a device capable of UI navigation. It is a capability, not its current state.
- `Navigator` is present while that device actively navigates a UI. Navigation systems require this tag.
- Player/game state adds `Navigator` for menus, dialogue and similar UI, and removes it while playing so the stick moves
  the player instead of a selection. Turning navigation off also clears its old selection.
- Do not add a second `NavigatorDisabled` state: absence of `Navigator` is the disabled state.
- A tracked hand has `ElementRaycaster`, `Position3D` and `Rotation3D`. Its pointer raycasts only while `Navigator` is
  absent; an active navigator keeps ownership of selection.

## Touch actions and item movement

- During gameplay, tapping an action icon selects that action. `ClickOnTap` prevents a gameplay tap from starting a hold or
  moving its item.
- Holding to move an item belongs to paused/menu interaction. A completed hold uses `HoldCompleted` before the ordinary
  data-transfer path.
- `action_data_ui` covers selection and paused hold transfers. `touch_actions` must enter the paused state before its hold
  fixture rather than expecting gameplay holds to move items.

## 3D pointing uses the shared UI caster

`ui3_raycast_system` casts a tracked device at the nearest visible `Canvas3`, converts the hit to canvas pixels and sets
the hand pointer's `ZevicePointerPosition` and `CanvasLink`. The existing `element_raycast_system` then selects elements
by their normal bounds and layers. Touchscreen fingers and these XR canvas pointers use a circular proximity cast with
radius `0.067 / 2` times the viewport's shorter side, choosing the closest candidate within a layer. Mouse and keyboard
keep exact point/rectangle hits. `layout3_system` maintains each 3D child's canvas-space `Position2` for this shared
path. There is no separate 3D element-selection pipeline.

A future canvas may opt into pass-through rays, continuing to the next visible canvas; that belongs in the canvas
adapter, not in another element picker.

The actions every device gives and the systems that read them: [engine/inputs.md](../engine/inputs.md).
