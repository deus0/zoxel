# Portals: ideas

What portals do now is in [portals](../modules/portals.md): both of a pair are in one realm, however far apart.

## Between realms (2026-12-25)

A portal in one realm to a place in another: a door to a different world, seen through it before you step in. Left for
later, far points of one realm come first.

What would have to change, as the code is now:

- the noise's seed is one for the whole program (`set_noise_seed`, src/maths/noise/noise_2.c, set by `spawn_realm`). Two
  realms open at once would make each other's land wrong: it has to be the realm's or the terrain's, before anything else
- `local_realm` and `local_terrain` are single globals, about 25 uses outside tests
- a save is a folder a realm, by its seed: a character that goes through leaves one and joins the other
- a portal's other end would be a realm and a place in it, saved as such, as the realm mightn't be open: linked once it is
- the other realm's opened as someone comes near, not as they step in (as a town's portal has its other region loaded,
  towns/sys/portals.c), and closed again when nobody's by either end
- a body keeps where it is in the doorway, how it's turned and how fast it's going, as now (`quad3_carry`, `quad3_turn`).
  Its items, skills and quests are its realm's blocks and data: what does one mean in a realm that hasn't got it?

To decide: what realms are to each other (the space map's other worlds, [map](../design/map.md)?), and whether anyone makes such a
portal or they're only found.
