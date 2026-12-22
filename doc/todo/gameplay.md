# Gameplay
Items, quests, saves: features to do, by module. The near queue is in [next.md](next.md).

## Items and Placing
- A rare item (head2 rare): a purple frame in its slot, a "Rare" line in its tooltip, 2D sparkles over its icon
  (like a shiny); then rarity on every item, framed by it; rarity tags exist (src/_/com: Common..Legendary), colours
  from the realm (queued: rarity-realm-colours)
- The placement gizmo shows more when placing several blocks; a 3D cube gizmo where a held block would go
- Crafting (not implemented): recipes and a working crafting ui
	- built from the ui modules, adding what they lack; the normal item ui, no crafting user references
	- a recipe links its items; can a flecs link carry a quantity (9 dirt make one super dirt)?
	- a dirt recipe for a bed: 3 dirt along the bottom, 2 on the middle of the sides (a 3x3 grid, 9 slots and an
	  output); taking the bed from the output uses the ingredients
- Placing animates its voxels: the block's voxels spawn in as fading particles, and a better placing sound
- Chickens drop chicken heads (5%), held in hand as a vox item
- A drop item button
- Vox model items in the world: flowers drop as theirs
- New items wait a moment before they can be picked up (queued: pickup-delay)
- An item's count goes up as its world item reaches you, not when it's picked up
- A pickup event to hook systems onto: picking up a body item dirties the body (queued: pickup-taken)
- Placing: the position locked from the click, the camera turning slower while locked (queued: placement-lock)
- Grass particles take the grass block's colour (queued: grass-particles-colour)

## Quests and Dialogue
- The starting quest (find a town) tracked from the start, rewarded with a coin (a coin model)
- A quest to craft a bed: the npc tells you how (the bed recipe, Items)
- Direction at the start: a player feels lost. An npc that sees a new player comes up, talks to them and gives the
  town starter quest (a tag on the player for npcs to find)
- Quest hand in rewards: particles (xp, coins and items paid: gam/zoxel/sys/quests.c)
- Long dialogue lines (not high priority): cut with ... now (text_truncate); show them in parts (Next shows the rest,
  the window animating between them), or scale the text to fit
- Dialogue choices: a conditional dialogue node, reply options in the games' dialogues, the footer grows to fit them;
  a hand in node with two answers (QuestDoneLink, QuestActiveLink)
- 10% of Boney npcs have a quest to give; the dialogue changes without one
- A quest accept ui between dialogue lines
- Tracked quests stacked in a list
- Quest markers from nearby characters: npcs track NearbyCharacters, a marker spawned by each nearby player's quest
  state with that quest, linked to that player, updated as it changes
- Quest overlays set from tracking when the datagrid spawns
- A text speed option: 1, 2, 3 (default 2)
- Escape closes the dialogue
- Dialogue generation: greetings and sentences from each npc's personality type
- Dialogue look: more contrast, a solid background; black bars sliding in from the top and bottom (instead of the
  fade); it fades in as you come near (within a chunk); a little animated cube over npcs you can talk to,
  animating more while talking
- Talking: aim the view down at small npcs (slimes, chickens) and at the npc's head, the dialogue above them; the
  talk distance 1 block shorter

## Saves, Realms and Game States

- Saves stress tested: a long played world (many chunks edited, npcs, items, bodies, quests) saved and loaded
  repeatedly, checked unchanged and timed, so the live world survives saving
- Stats saved: save base values without gear bonuses (or skip bonuses on load) so equipped gear's stats aren't
  added twice when reapplied on load
- Ragdoll: a shoulders-first squeeze for big bodies needs a limb-chain contact model (parts turning their chain, not
  pushing the body back); patch in scratchpad step4_all.patch
- Bodies (ragdolls) saved and loaded with their chunk, so they stay until looted; until then an unlooted body is removed after 120s (a stop gap)
- Clean up the legacy importer implementations: separate parsing from lookup registration, remove remaining global
  file-index arrays, and keep format-specific tests beside each owning module; the new file/type/Loaded flow is not a reason
  to leave old parser structure unreviewed
- Watch loaded asset files for modification timestamps and emit a Dirty reload through the same typed file jobs; keep
  watching platform-specific and opt in, with no polling or callback lists in each asset module
- Export and import game data (saves, settings), on android too: a new signing key or a reinstall wipes the app's
  data, so players need a way to keep their saves
- Characters' saves: only what changed from their base, cheap on disk, with a stress test; dirty flagged and fast
  enough for thousands of npcs, everything users can change (items, levels), future proof. A doc/plans doc first
  (doc/plans/saves.md is the draft)
- Save and load the player with the realm: its items (inventory, gear, actionbar), stats (levels, health,
  experience), skills, quests and body parts, so a continued game has what it had
	- by entity, not ids: save what each item or stat is (its realm item's name or seed), relink on load
	- tst: play, change items and stats, save, continue, everything matches
- The realm's blocks and data saved, so updates don't break old realms
- The realm clock, later: animations, the world (sky, doors), timers and particles on the realm's time
  (doc/plans/realm_clock.md)
