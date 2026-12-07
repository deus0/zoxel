# Spawning and deferred ECS work

Flecs defers structural changes made inside ordinary systems until the next synchronization point. This keeps iteration
safe, but a newly spawned entity and its relationships are not immediately visible to normal queries and child
traversal.

For spawn costs, prefab structure and non-fragmenting parents, see [engine/spawning.md](../engine/spawning.md).

## During a deferred spawn

- Anything spawned is deferred: its returned ID is only a placeholder until the merge. Keep that ID and only set its
  data through the `zox_` wrappers. Do not read its components or relationships, look it up again, or traverse it.
- `zox_get`, `zox_getv`, `zox_get_children`, `zox_get_child_by_id`, `zox_get_parent` and queries cannot be used on the
  new entity yet. Prefab children copied during instancing are deferred too.
- Pass required values and callbacks into the spawner. Set them on each returned child handle at creation, or put shared
  data and behavior on the prefab so instances inherit it.
- If work genuinely requires the merged hierarchy, react with an observer to a component or lifecycle tag on the new
  entity. Do not force a merge from inside a system just to make child lookup work.

For example, configure an icon using the handle returned by its frame spawner:

```c
entity3 spawn = spawn_frame(world, prefab_frame, prefab_icon, prefab_label,
    grid, position, frame_size, icon_size, label_font_size, array_index);
zox_add(spawn.y, DataUI);
zox_setv(spawn.y, ClickEvent, on_click.value);
```

Do not spawn a window and then recursively traverse its children in the same deferred operation to install callbacks.
That traversal can be empty even though the children will exist after the merge. Passing `on_click` through the datagrid
spawner avoids that ordering bug without a delayed repair pass.

## Prefab and instance pair

Put shared structure, defaults and behavior on the prefab. An instance then sets only the values specific to it:

```c
entity spawn_prefab_action_icon(ecs* world, entity base) {
    zox_prefab_child(base);
    zox_prefab_name("action_icon");
    zox_setv(e, ClickEvent, data_ui_action_event);
    zox_setv(e, IconIndex, 0);
    return e;
}

entity spawn_action_icon(ecs* world, entity prefab, byte action_index) {
    const entity icon = zox_ins(world, prefab);
    zox_setv(icon, IconIndex, action_index);       // a write through the reserved ID is allowed
    // zox_getv(icon, IconIndex) is not valid until the deferred spawn merges
    return icon;
}
```

The instance inherits `ClickEvent` and the other prefab data without a post-spawn child search. If the instance needs a
unique child, pass its configuration into the child spawner or define that child on the prefab; do not discover and
configure it through the new parent before the merge.

Keep creation and configuration in one owner, and let the engine's normal synchronization points and observers handle
the merged result. Do not control Flecs deferral directly in feature code or force work immediate just to read a new
entity: deferral groups table changes, and bypassing it can add table churn and frame lag.
