# Collections and memory ownership

Choose by lifetime and by what can change during the walk.

| Need | Use | Owner |
|---|---|---|
| Read matching entities | System fields, children, links or `zox_each_begin(T)` | ECS lends the rows for this pass |
| Move or delete rows in an immediate pass | `zox_each_collect` or `zox_children_collect` | Caller disposes the growable array |
| Keep a variable-length buffer on an entity | `zoxc_arrayd` with `zoxd_arrayd` | Component lifecycle owns the allocation |
| Store a genuinely fixed shape | A value such as `float3` or a bounded format field | Containing object |

## Collect before moving rows

An immediate removal can change the table being walked. Finish the walk before changing membership.
For example, a town being reset can discard its beacon children in a writable world.

```c
entity_array_d* children = zox_children_collect(world, town, zox_id(Beacon));
for (size_t i = 0; i < children->size; i++) {
    const entity child = children->data[i];
    if (zox_valid(child)) {
        zox_delete(child);
    }
}
dispose_entity_array_d(children);
```

The array holds handles. Disposing it frees the list only. Release it on every exit path. For a deferred
system that queues structural changes, direct iteration usually suffices. A local `entity found[16]` can
silently drop the seventeenth match. A frame budget should leave pending work discoverable.

See [collection helpers](../../src/_/flecs/dat/entity_dynamic_array.c),
[the immediate identity pass](../../src/saves/sys/identify.c) and [its batch test](../../src/saves/tst/identify_batch.c).

## Own a buffer once

[TextureData](../../src/textures/com/_.c) uses `zoxc_arrayd(TextureData, color)` and
`zoxd_arrayd(TextureData)`. The [array implementation](../../src/collections/arrays/arrayd.c) initializes
storage, clones elements on copy, frees the previous destination on move, clears the source and releases
storage on destruction. A shallow struct assignment would give two owners the same allocation.

Use generated helpers for resizing and copying. A pointer into `value` can expire on resize. Reacquire
component pointers after structural changes. For data accessed across workers, follow the owning type's
locking protocol for the whole read, including length and contents. See [thread safety](../engine/thread_safety.md).
Test growth, copy independence, move over an occupied destination and removal.
