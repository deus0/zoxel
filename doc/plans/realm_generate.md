# Realm generate: a realm's steps as work tags
Built (2026-12-22), as regions and tunks do
(doc/plans/generate_steps.md, src/_/fun/generate.c). The `GenerateRealm` byte stepped one a frame from 1
to 32 then 0 (src/realms/_.c:7, src/_/_.h:1830), never holding: 32 frames, 9-12 and 21-31 empty. Every step is a zoxel
system (gam/zoxel/<module>/sys/_.c:22-140); zixel's an OnSet observer (gam/zixel/eve/realm.c:8); zeland has none.

## Built (2026-12-22)
- Start: `realm_generate_start`, asked by `realm_generating` (src/realms/fun/_.c). A start while generating is held
  (`RealmGeneratePending`) and runs once it's done.
- Tags in each data kind's module: colorz.GenerateTheme, ui.GenerateStyle, shapes3.GenerateShapes, sky.GenerateSuns,
  musics.GeneratePlaylists, sounds.GenerateInstruments (the engine's own step, src/musics),
  achievements.GenerateAchievements, biomes.GenerateBiomes (a tunk's too), stats.GenerateStats,
  blocks.GenerateBlocks, skills.GenerateSkills, consumables.GenerateConsumables, items.GenerateBlockItems,
  parts.GenerateBodies, GenerateGear and GeneratePartGear (the chicken head), characters.GenerateCharacters,
  quests.GenerateQuests, dialogues.GenerateDialogues. The waits are section 1's, in gam/zoxel/<module>/sys/_.c's queries.
- Biomes: spawned once, the tag kept till each one's `Generate` is gone. A realm generated again keeps its biomes.
- Core ends a `Generating` nothing counted (src/_/fun/generate.c), i.e. a game with no steps.
- 6 frames to a done realm, was 32 (tst realm_generate, realm_restart, generate_uncounted).
The sections below are the plan it was built from.
## 1. Dependencies, from each system's reads (files in gam/zoxel/<module>/sys unless named)
| Step (value) | System, check | Reads, made by an earlier step | Waits on |
|---|---|---|---|
| clear (2) | realm_colors_spawn_system, colors.c:176 | the seed: makes the realm's theme | nothing |
| (3) restyle | same system, colors.c:178 | the theme, a child made the frame before | theme |
| biomes (3) | biomes_realm_spawn_system, biomes.c:13 | seed; each biome's blocks follow by its core Generate (src/biomes/pre/biome.c:15, gam/zoxel/blocks/sys/biome.c:116), in realm colours (blocks/ins/basalt.c:5) | theme |
| solar (4) | solar.c:24 | seed, its old suns (:28) | nothing |
| models (5) | realm_shapes_spawn_system, shapes.c:66 (models.c:2 is commented out) | nothing | nothing |
| stats (6) | stats.c:18 | theme (:22-25) | theme |
| blocks (7) | gam/zoxel/blocks/sys/realm.c:16 | theme (realm_color in 47 gam/zoxel/blocks files); adds BlocksDirty (:54) | theme |
| blocks_waiting (8) | none: realm_blocks_dirty_system (src/blocks/sys/indexes.c:34) fills BlockLinks | BlocksDirty | blocks |
| skills (13) | skills.c:13 | stats by tag (:23-40), theme (:107) | stats |
| items (14): food | food_generate_system, food.c:16 | StatHealth (:21), state stats (potions.c:8), ores (coins.c:7), theme | stats, blocks |
| items: block items | items_realm_spawn_system, items_blocks.c:29 | BlockLinks (:24): the realm's and biomes' blocks | blocks, biomes, !BlocksDirty |
| items: bodies | bodys_realm_spawn_system, body_parts.c:164 | shapes by name (src/parts/ins/chest.c:125, limb.c:84, head.c:20) | shapes |
| items: gear | equips_realm_spawn_system, equipment.c:283 | shapes (src/parts/ins/clothes.c:225), stats (:313), ores (:224, :329), the "slash" skill by name (:222) | shapes, stats, blocks, skills |
| equips (15) | same system, equipment.c:279 | the "head" body part (:258) | bodies |
| characters (16) | character3_realm_spawn_system, characters.c:49 | stats (src/stats/sys/character.c:252), theme (:99), chicken head (:177) | stats, chicken head |
| achievements (17) | achievements.c:9 | nothing (an empty TODO) | nothing |
| quests (18) | quests.c:73 | cookie (:79, food), top hat (:24, gear), basest coin (:33, food's coins), slime (:82) | food, gear, characters |
| dialoguetrees (19) | dialogues.c:21 | quests by name (:4) | quests |
| music (20) | music.c:12 | nothing | nothing |
| zixel (1) | gam/zixel/eve/realm.c:8 | seed | nothing |

The longest chain (theme, stats, skills, gear, chicken head, characters, quests, dialogues) is ~8 frames (guess).
## 2. Order problems
- No module order move: every step is in gam/zoxel, loaded last (src/main.c:31-33), so it names any engine tag:
  blocks.BlocksDirty (fragmenting, src/blocks/com/_.c:62), biomes.GenerateBiomes if reused (src/biomes/sys/_.c:23).
- blocks_waiting doesn't hold: nothing reads 8, it's the indexes' frame. Block items exclude `!BlocksDirty`, added
  in the merge that removes GenerateBlocks, so no frame falls between.
- Biomes take frames: each biome's blocks come by its core Generate byte, then src/biomes/sys/blocks.c:29 adds
  BlocksDirty; today 11 frames before items. Fit: the biomes system keeps its tag till every BiomeLinks biome's
  Generate is 0 (a check in its loop). A biome's Generate as a tag is core (~30 files), not this.
- Two parts in one system: colors (theme, restyle), equipment (gear, chicken head). A tag each (one per system):
  restyle `!GenerateTheme`, chicken head `!GenerateBodies`.
- No step needs the counter wait: only the readers want everything done, and they read Generating.
## 3. Readers of "realm done" (Generating is non fragmenting, src/_/com/_.c:15: checked in code)
- Done, engine 4: src/games/sys/state.c:57, src/sky/sys/spawn.c:67, src/stats/sys/character.c:21 and 26,
  src/chunks/chunks3/io/sys/block_table.c:87 (its query's GenerateRealm, io/sys/_.c:10, goes). Tools 3:
  src/debug/dbg/realm_blocks.c, block_views.c:224, src/towns/dbg/maps_dump.c:210. Tests 12 (each its module's
  tst): void_player.c:56, editor realm.c:31, model_views.c:256, parts _.c:59, outline_views.c:132, body_views.c:99,
  world_only.c:195, zixel lifecycle.c:104, zoxel _.c:80-81, graph_view.c:56, realm_models.c:35, poly_character.c:39.
  All become `zox_has(realm, Generating)`.
- Starts 17: state.c:105, src/editor/eve/menubar.c:60, src/debug/fun/realm.c:14, realm_blocks.c:158,
  block_views.c:221, maps_dump.c:205, and 11 in those tests (gam/zoxel/tst/_.c :77 and :85): realm_generate_start
  (GenerateCounter 0, Generating added). Fixtures at 0, 4: src/games/tst/state.c:21 and 46, src/sky/tst/clouds.c:134,
  src/chunks/chunks3/tst/io.c:315; the prefab (src/realms/pre/realm.c:6) sets GenerateCounter.
- Steps 18: 16 systems' checks and their 16 queries (gam/zoxel/<module>/sys/_.c), zixel's observer (gam/zixel/eve/_.c:25).
  Then the byte, its values and the increment go: 151 lines in 52 files in all, generated headers aside.
## 4. Steps for the work
0. tst realm_generate (gam/zoxel/tst, region_generate's pattern) on today's byte: the data each step makes (theme,
   biome blocks in BlockLinks, stats, items, the cookie quest's reward, a dialogue a quest), the frame each appeared,
   each after its waits'. It passes before and after every step below.
1. realms: GenerateCounter on the prefab, realm_generate_start, realm_generating (byte or Generating while both run),
   a realms step of its own (decision 3). Every reader and start uses them: mechanical, ~35 sites.
2. A step a commit, roots first so its waits are tags already: theme, restyle, shapes, solar, music, achievements,
   biomes, stats, blocks, skills, food, block items, bodies, gear, chicken head, characters, quests, dialogues, zixel.
   Each: its tag, an observer `zox_on_add(.., [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating)`,
   its excludes, generate_step_end. All mechanical but biomes and the two split systems (decision 2, section 2).
3. The byte gone: realm_generating becomes `zox_has(realm, Generating)`, the values and the increment deleted.
Decisions: 1. tags in each data kind's engine module (stats.GenerateStats, for other games too) or gam/zoxel's;
2. biomes' wait (section 2); 3. a game with no steps (zeland) never loses Generating, stalling tests that count it
(src/ui/tst/fixtures.c:167): a realms step of its own (the old clear, src/realms/mcr/_.c:1, empty now) or a core rule
ending a counter of 0 (core, needs approval); 4. a start while generating (below); 5. achievements, empty: a tag now?
## 5. Risks
- Regenerating (menubar.c:60, tools, gam/zoxel/tst/_.c:85): adding Generating that's there fires no OnAdd, so no
  work starts. Tunks hold a raised lod (TunkLodPending); realms can refuse the start while Generating and the caller
  retries, as only the editor and tests regenerate (a load makes a new realm, the_clean deletes it, state.c:41; guess).
- Steps don't clear old data on a second run: biomes append (biomes.c:26), stats spawn again (stats.c:27); the same
  today (guess, no test). The realms step is where a clear would go.
- 32 frames become ~8: tools that wait frames after (realm_blocks.c:192) change. A read missed here runs too soon:
  the data test sees a missing child. Reads by name count too: gear finds the "slash" skill.
- BlockIndex is the children order (src/blocks/sys/indexes.c:44) and biome blocks may land later: the test compares
  indexes before and after (block_table.c remaps saves).
