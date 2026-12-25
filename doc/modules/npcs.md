# NPCs

The characters that live in the terrain: a region's npc density comes from its towns, and each terrain chunk spawns its
npcs while its spawn zone is active. Kept ones (a pal, `NpcKept`) survive streaming, ghosts float over the ground, and
the module's settings (spawn rate, range, no npcs) are spawned on the app. Folders: com (components), sys (systems),
fun (functions), set (its key and limits), pre (prefabs), dbg, tst.

## Components

| Name | What it holds |
|---|---|
| `CharactersSpawned` | tag, the terrain spawned its npcs |
| `CharactersEverSpawned` | byte, ever spawned |
| `NpcSpawnZone` | byte, the zone a chunk spawns in, dirty: spawns wait till it settles |
| `ChunkCharacters` | link, a terrain chunk to the npcs it spawned, their home; on unlink they despawn unless `NpcKept` |
| `PopulationMap` | arrayd byte, a region's npc density per chunk column, 0 to 255 |
| `GeneratePopulation` | tag, a region's `PopulationMap` to make |
| `NpcHome` | byte, an npc's index in its home chunk's spawns, it comes back as itself, saved |
| `NpcKept` | tag, streaming leaves it be, its home doesn't spawn it again |
| `HomeChunk` | int3, a kept one's home chunk's place, saved |
| `SettingNpcSpawn`, `SettingNpcRange`, `SettingNoNpcs` | tags, the module's settings |

## Systems and events

All registered in `sys/_.c` (`zox_systems_characters3_terrain`).

| Name | File | What it does |
|---|---|---|
| `character_items_spawn_system` | `sys/items.c` | zoxp_spawn: on a character's `GenerateCharacter` dirty, spawns its inventory items into it |
| `population_map_system` | `sys/population.c` | zoxp_update: fills a region's `PopulationMap` from its towns |
| `region_population_generate_event` | `sys/population.c` | an observer on the `GenerateCounter` add (no `Region`, not `Generating`): begins the `GeneratePopulation` step |
| `characters_can_spawn_system` | `sys/can_spawn.c` | zoxp_update: sets each terrain chunk's `NpcSpawnZone` active, with hysteresis: on within `character_spawn_distance`, off one chunk past it, lod changes don't despawn |
| `terrain_characters_despawn_system` | `sys/despawn.c` | zoxp_update: clears `CharactersSpawned` on chunks whose zone went inactive |
| `npc_despawn_system` | `sys/despawn.c` | zoxp_update: removes an npc past its spawn distance or in an unloaded chunk, unless `NpcKept` |
| `terrain_characters_spawn_system` | `sys/spawn.c` | zoxp_spawn: spawns npcs per a chunk's `PopulationMap`, at most 4 a frame, links `ChunkCharacters` |
| `ghost_hover_system` | `sys/ghost.c` | zoxp_update: eases a ghost's `Velocity3D` so its bottom hovers over the ground under it (no gravity) |
| `npcs_settings_event`, `npcs_settings_on_dirty` | `sys/settings.c` | observers: apply the settings, `SettingNpcSpawn` sets `character_spawn_rate_max` to its value + 1, `SettingNpcRange` sets `character_spawn_distance`, `SettingNoNpcs` sets `disable_npcs` |

## Functions others use

The rest of `fun/` is `static inline` in its own file (population.c: none exported).

| Name | File | Used by |
|---|---|---|
| `spawn_character3_meta_ghost` | `fun/ghost.c` | `gam/zoxel/characters/sys/characters.c`: makes a humanoid kind (prefab) a ghost, one body for every ghost |
| `npc_keep`, `npc_let_go` | `fun/kept.c` | `src/pals/fun/captive.c`: keeps an npc (`NpcKept`, `HomeChunk`) so streaming leaves it be, lets it go |

## Tests

In `src/npcs/tst`, registered in `tst/_.c` and the test files.

- `population` — a region's npc density by its towns (fun/population.c)
- `region_population` — a region's population map, made once its towns are placed (npcs/sys/population.c)
- `region_generate` — a region goes through every module's work (src/_/fun/generate.c), towns after mountains
- `block_vox_hits` — the ray and collisions find all of a bed and a door (items/fun/multi_block.c)
- `furniture_rotation` — a bed turned to each of four directions (items/fun/multi_block.c, block data)
- `body_sim` — a body near is an active ragdoll's: its parts bodies on their joints (doc/design/physics.md Bodies)
- `body_joints` — a near body's joints stay within their limits (doc/design/physics.md Bodies: joints from generation)
- `body_death` — a dead body falls as a ragdoll and lies (doc/design/physics.md Bodies: its fall is its death)
- `body_drops` — a dying character drops one of its body parts rarely, two more rarely, never its whole body
- `body_stairs` — a body walks up stairs rising smoothly (doc/design/physics.md: stairs are climbed by the feet)
- `ghost_body` — the realm's ghost (doc/design/ghosts.md, fun/ghost.c): a humanoid with no legs, see through
- `npc_spawn_locks` — only asynchronous cloned or combined bodies wait on child-vox bounds
- `chest_weights` — a humanoid's mesh moves with its voxels' bones
- `npc_skeletons` — humanoid npcs get their bodies (they were invisible)
- `npc_stats` — every npc gets the realm's base stats (bulk spawned, character_stats_system)
- `npc_speed` — a slime is slow and slow witted at the start, a villager quicker (stats/fun/speed.c)
- `npc_glance` — a humanoid npc's head turns to the player walking by (ai/sys/glance.c, bones/sys/head_look.c)
- `dialogue_aim` — in a dialogue the player's view aims at the middle of the speaker's head (bones/sys/head_look.c)
- `hit_sound_links` — blocks and npcs link what they sound like hit (sounds/bop/hits.c, sounds.md)
- `links_cleanup` — deleting a link's target removes the link, and owned links delete their holder
- `npc_despawn` — an npc past its current chunk's spawn margin is deleted, one inside it stays, even if its home is inactive
- `stream_npcs` — a streamer crosses chunks, npcs spawn and despawn with their chunks
- `npc_wander` — naturally spawned npcs in a real game move after their spawn initialization
- `npc_leash` — an npc wandering far from home walks back towards it (ai/sys/wander_system.c), manual (its heading alone is ai's `npc_home`)
- `npc_attacks` — an npc the player hits fights back and hurts the player
- `npc_attack_void` — one stationary npc shoots one dummy without a player, terrain or generated game data
- `npc_flee_hurt` — a fighter hurt badly flees its attacker (ai/sys/behaviour_system.c, npc_flee_health), manual (its fleeing alone is ai's `npc_behaviours`)
- `npc_skill_choice` (src/ai/tst) — an npc picks its skill by its threat's distance and what's ready (ai/fun/skills.c), a bare npc; `npc_skill_switch`
  (manual) in a level
- `shoot_burn` (manual) — a shot burns who it hits in a level; the burn alone is `skill_burn` ([skills](skills.md))
- `npc_aura_poison` (manual) — the game's death aura poisons who's in it, in a level; an aura alone is `aura_poison` (skills)
- `npc_route` (src/ai/tst) — an npc on a route (`RouteNext`, src/ai/sys/route.c) goes on to its waypoint's next near it, round again at the end
- `npc_sight` (src/ai/tst) — who an npc sees and fights: ahead, behind, too far, past a wall, the next chunk, a pal, a villager's
  pick (ai/sys/sight.c), bare npcs; `monster_sight` (manual) slimes and a player in a level
- `slime_pounce` — a slime's melee is a pounce (skills/sys/pounce.c)
- `slime_tentacle` — a slime whips its tentacle (skills/sys/tentacle.c)
- `slime_tentacle_wall` — a slime's tentacle stops at a wall (it hit through them)
- `villager_guard` (manual) — a villager fights a slime in a level; the rule alone is `npc_sight`
- `dungeon_monsters` — a dungeon's monster rooms spawn their monsters as a chunk holding their floor spawns its npcs
- `town_villagers` — every town has villagers: each chunk inside a town spawns one at least, its first a villager
- `town_villagers_xr` — the same ready and check as `town_villagers`
- `npc_talk` — game test (bsh/game_tests/run.sh npc_talk): talking to an npc as a player does, aimed at it, a right click, then its gamepad's Next and A till the dialogue ends
- `coop_npc_talk` — the same ready and check as `npc_talk`
- `npc_quests` — some villagers give quests, not all, and not all the same one
- `quest_dialogue` — a quest giver offers its quest to a character without it, then remembers it gave it
- `quest_marker` — a quest giver's marker shows the player's state of its quest, and keeps it when it respawns
- `find_quest` — the starting quest: find a town, talk to someone there, 3 cookies (quests/fun/reward.c)
- `npc_kept` — an npc kept (NpcKept: a pal) through its chunk's streaming, stream_npcs' world and streamer
- `npcs_after_load` — a loaded game has npcs round the player (they were gone after loading, outside towns)
- `npcs_after_load_world` — the same ready and check as `npcs_after_load`, a longer timeout
- `npc_far_hidden` — NPCs past the near distance hide instead of drawing at lod 0, and show again when near
- `settings_apply` — a setting changed reaches its module and is saved: each module's settings observer
- `settings_spawn` — every module's settings are on the app, each once (spawned by App Initialize observers)
- `settings_drag` — one changed every frame (a slider dragged) reaches the game each frame, not only the first
- `settings_load` — a settings file loaded (LoadSettings run) sets the game's values, its bad lines skipped
- `settings_persist` — a file loads at boot, exact values save, then load again after the game's values change
- `settings_restart` — one app launch saves known values, the next launch checks them after boot
