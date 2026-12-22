# Links

A town looks up its beacon through `BeaconLink`. The beacon watches a character through the existing
[`CharacterLink`](../../src/characters/com/_.c). Declare each relationship once in the module that owns
its meaning. Put each link on the entity that needs to follow it.

```c
// BeaconLink is registered in the components example.
zox_set_link(world, town, BeaconLink, beacon);
zox_set_link(world, beacon, CharacterLink, character);
const entity watched = zox_get_link(world, beacon, CharacterLink);
```

Read after deferred commands have merged. A missing target returns zero. Check it before reading components.
To clear the selection, call `zox_set_link(world, town, BeaconLink, 0)`. To replace it, set the new target
directly. An unlink and a relink queued together lose the replacement: a link without an unlink callback ends with no
target (tst links_api, 2026-12-23).

| Registration | When to use it |
|---|---|
| `zoxd_nf_link(T)` | One current target. Deleting it clears the link. |
| `zoxd_nf_links(T)` | Several unordered targets. Use `zox_link` for each. |
| `zoxd_nf_link_owned(T)` | The **source** must die when the target dies. |

These relationships avoid table moves. Read them inside the loop. A link creates no automatic reverse link.
For lifetime ownership or ordered entries, see [hierarchies](hierarchy.md). For cleanup on replacement or
deletion, see [unlink callbacks](../engine/links.md).

See [ActiveMesh](../../src/rendering/com/_.c), [direct replacement in node startup](../../src/nodes/sys/start.c)
and [links_api](../../src/_/flecs/tst/links.c).
