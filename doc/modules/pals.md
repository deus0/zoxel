# Pals
Catching characters with Zoxballs (src/pals). A caught character is the same entity all along: held, put away and
owned, never copied or made again. Design: [zoxemon.md](../design/zoxemon.md).

## The Zoxball

`ItemZoxball` (an item that stacks, `/give item me zoxball 10`): used, its user swings a ball back over the shoulder and
throws it. It's used up as it leaves the hand, whether it catches or misses; a throw cut short by its user's death isn't.
It's held a little smaller than it's thrown (`ItemHeldSize`), so it can be seen past.
The hand's empty for the throw, then the stack's next is in it (`ZoxballHandEmpty`).

A kind of ball is a realm's item: its `Color`, `ZoxballPower` (times the chance) and its models, each a model nodegraph
(ins/model.c): the whole ball shut, held, dropped and its icon, and the two halves of the one that's thrown
(`ZoxballLidModel`, `ZoxballBaseModel`), so it opens. Another kind is another item of `spawn_realm_item_zoxball`,
the capture stays one.

A ball is in one stage at a time, a tag each and a system each (`zoxball_stage`, sys/):

| Stage | What it does |
| --- | --- |
| `ZoxballInHand` | in the throwing hand through the windup, leaves it at the swing's mark |
| `ZoxballFlying` | an arc to what's aimed at (`maths_ballistics`), helped onto a body it's nearly on; bounces |
| `ZoxballMissed` | hit nothing it can hold: lies there, then fizzles |
| `ZoxballCatching` | springs back off its hit, opens, draws the body in as a stream of motes, snaps shut |
| `ZoxballDropping` | falls and settles; the result's rolled as it does (`ZoxballHolds`) |
| `ZoxballDeciding` | up to three wobbles, dimmer or brighter each: held through them all it's caught, else it shudders and bursts |
| `ZoxballSealed` | caught: a gold ring, its name, and it waits to be picked up, or shakes and lets it go |
| `ZoxballCollecting` | on its way to its thrower's hand |

- the chance (`capture_chance`): low at full health, climbing as it's hurt, fastest near none; then its level and the ball's
  power. The table's at level 1
- the realm's kinds (gam/zoxel/items/sys/zoxballs.c), a tier a metal of its coins', named after it and
  that ore's colour; `/give item me zoxball_2` by tier, as names are each realm's own:

| Kind | Power | Whole | Half health | A tenth left |
| --- | --- | --- | --- | --- |
| `zoxball` | 1 | 6% | 28% | 59% |
| `zoxball_2` | 1.6 | 9% | 44% | 94% |
| `zoxball_3` | 2.4 | 14% | 66% | 97% |

- who it can't hold (`capture_refusal`): a player, the dead, one already owned, one another ball has (`PalCaptive`)
- held, a character is out of movement and collision (`pal_hold`), then put away (`pal_put_away`): out of its fight and
  its chunk, its whole tree disabled, so no system sees it
- broken free it leaps from the ball back to where it stood (`pal_bring_out`, `pal_release_system`), itself again
- a sealed one's no one's till its thrower picks it up: it's theirs then (`pal_own_in`), and saved from then. Left lying
  it shakes for its last `zoxball_free_warn` seconds and at `zoxball_free_time` opens (`zoxball_free`): who's in it is
  let go where it stood, wild again and no one's foe. With the land there not loaded it goes as any npc of it does
- a pal keeps its kind of ball, by the kind's name (`PalBall`, saved): it's held, thrown and beamed in with that, its icon's
  glow and its motes that colour. One from before, or whose kind's gone, has the realm's plainest
- A game that ends takes the ball and its captive

Its sizes, times, chances, colours and sounds: src/pals/set.

## Whose they are

`PalOwner` links a pal to its owner: the player, whichever character is theirs, or a character without a player. Only
`pal_own` makes that link, once. `PalOrder` is its place in the collection (`pals_collect`). Its name, model, stats, level,
skills and items stay on it, so nothing else records them. Stored, summoned and resting are read off it:

| State | How it's told |
| --- | --- |
| stored | disabled, all its tree: no system runs for it |
| summoned | `PalSummoned`, from the call until it's called in |
| on its way | `PalReleased` coming out, `PalRecalled` going in |
| resting | `PalRestUntil` ahead: it fainted, and can't come out for `pal_faint_rest` seconds |

## Out with its owner

- `pal_summon` brings it out near its owner, or says why not (`pal_summon_refusal`); `pal_dismiss` calls it in;
  `pals_call` calls all of them in, or out as many as can be
- how many at once: the Active Pals setting (2, up to 6), an owner's `PalLimit` over it
- `pal_follow_system` aims it at its place behind its owner, the npcs' own movement walks it there. Stuck, or
  `pal_lost_distance` off, it's fetched; no room by its owner, it's called in, and none's summoned there
- in its ball it gets back 2% of its health a second

## In the action bar

A slot links the pal itself (`DataLink`), no copy and no item: it doesn't drop when its owner dies. It's in one slot at a
time (`pal_slot_once_system`), and its ball is held while it's picked (`ActionHeld`). Used (sys/use.c, `ActionOwnUse`: a
stored pal is disabled, so no timer of its own runs):

- stored, its ball's thrown just where it's aimed, with no help onto a body as a catching throw has, so it can go past a
  monster and the pal come out behind it. It opens where it comes to rest (`ZoxballSettling`)
- a foe the ball hits on its way it's knocked off, to land beside them, and they're the pal's to fight (`ZoxballFoe`)
- out, the arm's held out straight at it, its ball open on the palm, and a beam draws the pal back into it
  (`ZoxballBeaming`, `skeleton_palm_out`: [bones](bones.md)); beside or behind, the upper body turns to it, not the legs
- held down it's one use (`pal_use_wait`)

The throw's to be tuned by playing: its reach, arc, knock back and how long it rolls are in set/.

A slot's link to a pal isn't saved: the pal has a journal of its own, loaded after its owner's character (`SaveApart`,
saves). The pal keeps which slot it's in (`PalSlot`, fun/slot.c), saved
as it changes, and is put back there.

One that's out, its icon taken off the bar and put down anywhere else, is called back in (`pals_slots_return`); moved to
another slot, or on the mouse still, it stays out.

Its icon, in the bar or a window, is as a skill's (ui/overlay.c): out, little blocks march round its slot (`IconOn`,
widgets/sys/shine.c); resting, it's overlaid, shrinking as it's nearly ready; stored, neither.

Its icon (fun/icon.c) is a [model icon](nodes.md#model-icons), its ball's colour glowing behind it: a slime whole, a
villager waving, a hand on its hip, all of it in the middle (parts/fun/pose.c turns its limbs' voxels
at their joints into a model of the icon's own). It's made as the pal's put away, or once it's dressed, and is its
`TextureLink` from when it's drawn. While its body's still being made it's asked for again, a few times a second
(`PalIconWanted`); one in the bar with no body yet is dressed for it.

## Fighting

`AllyLink` links a pal to its owner's character (combat/fun/allies.c). Allies can't damage, burn or fight each other.
`pal_guard_system` picks who it fights, a few times a second: whoever's on its owner, then whoever's on it, then on the
owner's other pals, the nearest within `pal_guard_distance` of its owner. The npcs' ai does the rest: it aims, closes in
and uses its skills. A foe dead, gone or running is left, and the pal goes back to following. A timid pal (`Coward`)
stays by its owner. Its kills give experience to it and to its owner.

A pal doesn't die: at no health it faints (stats `Faints`, `Fainted`) and goes in to rest.

## Saves

A pal's journal is `<realm>/pals/<player>/<its ID>.journal`, begun when it's owned (sys/journal.c, fun/save.c). It's the
character's own save, no second record: its `ID`, its kind, `Seed`, stats, skills, items, `PalOrder` and `PalSummoned`.
It's written as it's put away and when the game ends. Loaded, it's its player's again, and one that was out comes out.
A realm's kinds are named by their name and seed, the same each session, so a journal finds its kind.
Its body isn't saved: it's made again the first time it's out. What it wore it wears again, its stats counting it once.

A kept npc (`NpcKept`, npcs/fun/kept.c) isn't streamed out with its chunk. Its home's saved with it (`HomeChunk`,
`NpcHome`), and that home doesn't spawn it again. Every other npc spawns and leaves as before.

## On screen

- a player's pals are in slots, as items in an inventory: their box (`PalBox`, fun/box.c), the action bar, the viewer's or
  the mouse, one place at a time. Put in a slot it stays there, its place saved with it (`PalPlace`, as `PalSlot` for the
  bar); newly caught it's the first empty one's. The box grows a row as it fills. Only pals go in its slots (`SlotType`)
- the Pals window (taskbar, ui/window.c): the box's slots in the grid every slot window has, its columns fit its width and it
  scrolls. On its footer how many there are and are out, and the viewer's button, lit while that's open (`LitFrame`).
  Its windows have an element style of their own (`MenuPals`)
- the viewer (ui/viewer.c, the window's button): a slot (`PalViewSlot`) a pal's put in to see it: its model turning, its level,
  skills and health. The slot's beside what's said of it. Shut, it's back in its slot of the box
- each that's out has a panel under its player's stats (ui/party.c): its icon, name and health; not on 3D huds
- one loaded and not out yet has no body to show, nor an icon if it's of parts: the window open, it's dressed (`pal_dress`, sys/dress.c), a few frames out of
  sight, then put away again
- F, or up on the pad: all in if any's out, else out as many as can be
- `/pal` lists them, `/pal <number>` summons one or calls it in, `/pal all` is the key

## Cost

perf_pals, release, software rendering, a frame of 16.2ms without any (2026-12-24):

| Pals | A frame over none | The pals' own systems |
| --- | --- | --- |
| 200 stored | 0.25ms | 0.004ms |
| 200, 2 out | 0.40ms | 0.012ms |
| 200, 6 out | 0.51ms | 0.015ms |
| 200, 20 out | 0.93ms | 0.022ms |

## Later (2026-12-25)

- beaming one in, its owner's legs turn to it too: only the upper body does

## Not made yet

Genetics, breeding, affection, mutations, evolution and personalities: each would be more components on the same
character, saved in the same journal.

Tests: `capture_chance`, `zoxball_catch`, `pal_rules` (whose they are, the limit, allies, fainting, the box) here, each
under 3 seconds; `npc_kept`
(npcs: streaming); manual, in the game, `zoxball_throw` (each stage's pictures), `pals_journey` (caught, summoned, follows, fights,
stored, left and continued twice), `pals_window`, `pal_bar` (thrown from the bar, beamed in, thrown at a foe), and `perf_pals`; `maths_ballistics` (maths).
