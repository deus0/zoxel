# Hierarchies and cleanup

Choose the parent by lifetime. Deleting a town deletes its beacon. Deleting the watched character only
clears the beacon's `CharacterLink`. The next [range check](systems.md) then extinguishes it.

```c
// Inside spawn_beacon, where e is the instance and parent is its owner.
zox_set_parent(world, e, parent);
```

- Use `zox_get_parent(world, e)` to walk up and `zox_get_child_by_id` to find a particular role below it.
  A child added during deferred work becomes discoverable at the merge.
- For many different parents, `zox_set_parent_non_fragment` lets similar children share tables.
  Check [parenting constraints and prefab children](../engine/hierarchy.md) before changing representation.
- For a sequence, use ordered children and an explicit index where needed. Relationship iteration order
  cannot identify a slot. A prefab variant inherits defaults. A child attached to a prefab creates a
  separate child on each instance.
- Transform hierarchies use local position and rotation to derive world values. Check `DisableParentTransform`
  when a lifetime child must keep its own world transform.

## Who releases what?

Let the parent cascade handle ordinary children. When removing a relationship has extra consequences,
register `zox_on_unlink` after defining the link. Its callback receives the world, source and former target.
Check which endpoints are still valid. A replacement can unlink two live entities. In
[Maps](../../src/maps/com/_.c), deleting an NPC also deletes its surviving markers on other trees.

For cleanup tied to a component leaving an entity, follow the removal observer in
[Nodes](../../src/nodes/eve/_.c). Keep buffer ownership in [component lifecycle hooks](collections.md).
This puts cleanup on every removal path, including parent deletion. If a gameplay event means “left town”,
emit it at the transition. Teardown can also remove the membership tag.

Check explicit removal, replacement, target deletion and parent deletion with
[children](../../src/_/flecs/tst/children.c) and [links_api](../../src/_/flecs/tst/links.c) as models.

## GPU resource lifetime

A GPU handle can exist before its contents are ready and remain in use after its entity disappears.
[Mesh creation](../../src/rendering/rendering3/pre/mesh.c) initializes `MeshRenderCount` to zero.
[Upload](../../src/rendering/rendering3/sys/mesh_update.c) publishes the index count once the buffers
are populated. On restoration, verify that the same meshes become drawable again.

[Vulkan program disposal](../../src/graphics/vulkan/fun/programs.c) queues a program with the serial of
the recording frame. Waiting only for previously submitted frames would miss commands already recorded
in this one. The [disposal test](../../src/graphics/vulkan/tst/dispose.c) checks both halves of the
contract. The program survives the request and disappears once the frame has finished.
