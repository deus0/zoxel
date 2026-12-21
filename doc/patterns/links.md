# Links

A link points one entity at another it doesn't own: a player at the beacon it's near. Links are non fragmenting
tags (`zoxd_nf_link`): linking never moves an entity between tables, so link freely, one target each or many. The
whole of it (unlink callbacks, many links, owned links) is in [engine/links.md](../engine/links.md).

```c
// src/beacons/com/_.c
zox_tag(BeaconLink);        // a player -> the beacon it's near
zox_tag(BeaconLinks);       // a beacon -> the players near it
// in zox_components_beacons:
    zoxd_nf_link(BeaconLink);       // one target: linking again replaces it
    zoxd_nf_links(BeaconLinks);     // many targets, in no order
```

```c
zox_set_link(world, player, BeaconLink, beacon);            // link, the old target let go
const entity beacon = zox_get_link(world, player, BeaconLink);  // 0 if none
zox_set_link(world, player, BeaconLink, 0);                 // unlink
```

- a pointer at an entity is a link, never a raw `entity` field (`zoxc_entity`): a link is cleaned up when its target
  is deleted, a field points at a dead entity
- the link's on the entity that reads it: who asks "which beacon?" holds `BeaconLink`
- a link that dies with its target: `zoxd_nf_link_owned`
- avoid links in system queries: read them with `zox_get_link` in the loop

Real: [src/rendering/com/_.c](../../src/rendering/com/_.c) (`ActiveMesh`, a material's shown mesh),
[src/_/flecs/tst/links.c](../../src/_/flecs/tst/links.c) (tst links_api: every claim here checked).
