# Refactors
Code to restructure, cleanup and optimizations. New features are in [next.md](next.md), bugs in
[bugs.md](bugs.md). Done items move to [done.md](done.md).

**Contents:**
- [Priority](#priority): [In progress](#in-progress), [Small](#small-a-few-hours), [Medium](#medium-a-day-or-two), [Large](#large-a-week-or-more)
- [Engine-wide](#engine-wide): [Consolidating components](#consolidating-components)
- [By module](#by-module): [Sounds and Music](#sounds-and-music), [Terrain and Chunks](#terrain-and-chunks), [Generation, Biomes and Regions](#generation-biomes-and-regions), [Blocks](#blocks), [Models and Vox](#models-and-vox), [Characters and Npcs](#characters-and-npcs), [Bodies and Animations](#bodies-and-animations), [Combat, Skills and Stats](#combat-skills-and-stats), [Items and Placing](#items-and-placing), [Quests and Dialogue](#quests-and-dialogue), [UI and Huds](#ui-and-huds), [Map](#map), [Rendering, Lights and Cameras](#rendering-lights-and-cameras), [Gizmos, Debug and Tools](#gizmos-debug-and-tools), [Editor](#editor), [Saves, Realms and Game States](#saves-realms-and-game-states), [XR](#xr), [Module tests](modularity.md#module-tests), [Tests](#tests)
- [Optimizations](#optimizations)

## Priority

Audited against live code 2026-12-21 (the items from the old Larger refactors and Engine lists, the rest of this doc
is next, 50 at a time). Smallest first, an item is open only while live code still does what it wants changed.

### In progress

- Byte states to tags (doc/engine/states.md, Invisible done 2026-12-21; GenerateRealm 2026-12-22, done.md). Each left is a
  multi-step machine, not one on/off, so a tag a step or a written order (as GenerateTexture):
	- (GenerateRegion, GenerateTunk and GenerateChunk are work tags since 2026-12-22, done.md)
	- ChunkLodDirty: generate, generating, spawn, toggle (1 to 4), read by value in transition.c, sides.c, lights
	- Dirty states to tags (decided 2026-12-22), one state a commit, on a branch till it's measured. Performance
	  decides, not tidiness:
		- why: a byte's increment system walks every chunk every frame (~0.4ms). Against: a tag moves its chunk to
		  another table each time it's added or removed, and one chunk crossing dirties thousands at once
		  (engine/experiments.md: `RenderDistanceDirty` removed when settled, streaming p99 19.35 to 23.47ms)
		- how: `zoxc_dirty(T)`, `TDirty` the frame it changes and `TUpdate` the whole next frame, readers on `TUpdate`
		- lands if: `perf_stream --release` (far 8) and `perf_terrain --gpu` (far 24, experiments.md) are no slower
		  than the commit before it, average fps and slowest frame, a few runs each. Slower: that state stays a byte,
		  its numbers go in engine/experiments.md
		- 1. `StreamDirty`, `StreamDirty2`: on a streamer, not on chunks: done (done.md 2026-12-22)
		- 2. `RenderDistanceDirty`: done, gone: the set of `RenderDistance` is the event (done.md 2026-12-22)
		- 3. `RenderDepthDirty`: done, gone the same way (done.md 2026-12-22)
		- 4. `LightOctreeDirty`, `NpcSpawnZoneDirty`: done, a pair each (done.md 2026-12-22)
	- PlayerStateDirty, ActiveActionDirty, GenerateCharacter: state machines read by value, left as they are
- Left of the shared `Generate` byte, a generic tag since 2026-12-22 (done.md): `GenerateTown`, a byte with two steps
  (homes, then roads): a tag a step. `GenerateCharacter` stays, a state read by value. Regions, tunks, chunks and realms
  stay on core `Generating` (decided 2026-12-22): their steps' observers and counter are on it

### Small (a few hours)

- Lit meshes' sun is three globals (`render_sun_direction`, `render_sun_light`, `render_ambient_light`,
  src/rendering/set/light.c) set as uniforms in vox_render.c for colored3D_lit: make it a light source entity (the
  realm's `Sun`, day and night), read through the camera's view block, and the globals go; tst lit sets its own sun
- The gles2 build (`zox_gles2` 18 uses, `zox_disable_ubos` 6, opengl/_.c): nothing builds it (the makefile's
  run-gles2 needs a build-gles2 that's gone), and it has no uniform blocks, so every 3D shader's view block
  (res/shaders/view.glsl) breaks it. Remove it and its `zox_disable_ubos` / `zox_disable_instancing` branches, or
  bring it back with a fallback
- Events: StreamEndEvent (8 uses, and other function events) to observers
- Block model spawning out of the block_vox_meta functions (`spawn_block_vox_meta` still takes a SpawnBlock struct,
  models/ins/block_meta.c)
- Tooltip systems: a deselect closes by an observer (Deselect), none yet (tooltip_deselect_system is a system); the
  select stays a system, as an observer on Select a fast flick lost the last icon's text (tst tooltip_flick);
  tooltip_deselect_system stays as the flick's safety net
- A blocks tool (bsh/tools/blocks.sh, doc/engine/tools.md, not made yet): every block's baked faces into
  tst/blocks/, and a scene of the placed model blocks (grass, flowers, doors) several times each, to see their
  variations
- Tools out of the test harness, the rest (body, poses, ik_poses, walk, punch, model, gpu_lights, gpu_mesh,
  compare_backends, compare_meshing and sample_report are in bsh/tools): those that run a `*_views` test become a
  game flag doing the job and quitting (as `--maps`, towns/dbg/maps_dump.c), the test then calls the same functions
  and checks what they make; items/tst/all.c, the all items cheat, is a debug tool
- Tests of a block's properties, not of a door (2026-12-23): light_pass on a made up block (queued: light-pass), then the
  light door_glow and door_sky check on that block too, the doors' own keeping only that a toggle switches the door on
- Move damage_terrain_block's queue entry point (12 uses) beside the terrain damage system that consumes it (skills
  owns the entry point, vodes3 the application), so terrain edits don't depend on combat skills
- Queue delays by time, not frames
- The pickup collider a child entity of the player

- The nodegraph window names other modules' nodes: step labels and ends from texture and model tags, which graphs preview,
  pin types, model properties called directly (editor/ins/nodegraph/collect.c, value.c, preview.c). Each module registers
  its own, as add_graph_node_kind and add_node_preview do (from the review of the window, 2026-12-22).
- The old capture tools leave the test runner for their module's `dbg/`, each behind a launch argument as `--blocks` is
  (src/debug/dbg), its script in bsh/tools the same name (2026-12-23). `grep -rn "zox_tst_set_tool(" src gam` lists them, 24:
  - src: color_themes, screenshot, block_views, nodegraph_capture, face_views, hand_poses, lod_flyby, xr_wrist_stats,
    continent_sheet
  - gam: build_views, guard_view, move_views, dungeon_view, big_map, graph_view, editor_playtest, sky_clouds, terrain_playtest,
    occlusion_count, aesthetic_town, aesthetic_particles, view_home, chest_view, cave_view
  - Any that checks something (xr_wrist_stats and sky_clouds do) stays a test and only loses its tool mark
  - Then `zox_tst_set_tool` goes
- Low priority: the nodegraph tool folders named as the module folders say (doc/howto/onboarding.md, `dbg/` for
  debug tools): src/nodes/tool, src/models/tool and src/textures/tool to `dbg/`, and src/debug/tol; after the tool
  work in them is committed

### Medium (a day or two)

- Split block_damage_queue_system's health/edit work from its sounds, popups and crack effects; terrain damage should be
  testable with a block manager and chunk alone, without realm-stat or presentation setup
- Share the tests' cpu/gpu drawn-face readback and voxel-face lookup rather than each test reimplementing vertex
  strides, packed directions and gpu command reads
- Block activations (doors opened and shut, gravity cubes switched) on a queue like block edits (VoxelNodeQueue)
	- now terrain_set_active sets ActiveOctree straight (items/fun/multi_block.c), so chunks3/net can't see them to
	  share with a room: queued with an origin (zox_voxel_origin_*), its net code shares them as it does edits
- Chunk datas self contained: their own max depth, not the global `terrain_depth` (TerrainDepth was renamed, the
  global is still read, i.e. chunks3/fun/lods.c)
- A window's title as data, its header spawned by a system: spawning only sets data, the header code apart
- No restore or dispose systems: queries in the gpu restore and dispose functions (systems cache their results a
  frame), i.e. active_action_restore_system, lights3/sys/gpu_restore.c
- Fewer VoxLink uses (20) where the chunk, tunk or region is a parent
- Keyboard key helpers currently walk sibling zevices for each key read. Measure input-heavy and movement profiles, then use
  direct entity links or a cached ECS query if that cost matters; do not add a shadow array or callback map
- The mouse turns the head, the camera rides it (2026-11-22, LookHeld still 16 uses, first_person_look 4):
	- the look's pitch is the first person camera's own turn on the head: the head bone stays straight ahead, so
	  other players see every player's head looking straight ahead (multiplayer), and what reads the look (the
	  guard's swing, the body's lean, the dialogue aim) finds the camera first
	- the mouse pitches the head (head_look_system's ahead), the camera on it at the eyes: the look is the
	  character's state, free roam keeps it with no copy (LookHeld, LookHeldEye and first_person_look go), the
	  lean's head turn and the dialogue's aim are turns of the one head
	- check: the camera's height and looking down into the body (head_camera_offset turns with the head about the
	  neck), tests pitching the camera (guard_pitch, free_roam_pose, dialogue_aim) pitch the head
- lod_flyby (terrain/tst/lod_flyby.c, bash bsh/tools/flyby.sh), unfinished (2026-11-23): a camera flying the terrain,
  recorded (flyby.gif), each frame's blinks and light pops against the 2 before, its worst frames as pngs
  - works: no player or menu (zox_tst_world_setup), its own camera a streamer (only a streaming camera culls chunks),
    its local transform set too (set alone, Position3D stayed at the origin), the game's --far 16
  - to do: its height over the land (zox_tst_flyby_ground) looked under it, check a frame; ~0.5 fps on lavapipe (the
    pixel checks a frame and the gif): try --gpu, fewer checks; then thresholds for its blinks and pops, a check on them
  - perf_terrain has the same culling problem: its viewport camera isn't a streamer, so the menu's camera culls chunks
- Tests in their own place (2026-11-22): the game tests in gam/zoxel/tst back to their modules one at a time, each
  on a fixture of what it uses (doc/plans/module_tests.md: sky, models, pickups, maps, items, quests done 2026-12-19)
  - few are needed (2026-12-23): `bash bsh/tst.sh list --game-suite` keeps the 15 of zoxel's own content (its realm, block
    graphs, sky, guards, clothes, boot menu, music). The 37 in play_tests (gam/zoxel/tst/_.c) check engine features by
    playing the game, so they are game tests, out of CI: each moves to its module on a small fixture, or goes once an
    engine test checks the same
  - each one moved is checked to fail with its code broken; statbars_hide failed on the stats fixture
  - tests that span modules sit where the build order lets them, a tst module last in the build: mirror_hat (now in
    gam/zoxel/tst/actions), vodes/doors/tst/door_sky.c and door_light.c use terrain/tst/glow_relight.c's room helpers
- Thread safety (doc/engine/thread_safety.md, tst pipeline_syncs):
	- 10 merges (from 19), under 10: the transform chain is 5, billboards could rotate inside the hierarchy walk
	- stream_npcs segfaulted once in a full suite run (before the octree barrier), watch for it
- Pipeline phases reoptimized (approved later work): zoxp_bodies (ragdoll bone bodies, between zoxp_locals and the
  transform hierarchy) added 2026-12-14 as its own barrier; review the phases and merges per frame as a whole
- Cleaner build system logs
- An import call for the import workflow
- More component checks (zox_has, safety checks), caught while testing
- A features.md listing every feature by module, and what's missing against other game engines
- Node pins generic, later (decided 2026-12-22, not now): generic `PinA`, `PinB`, `PinC` (a node has a set number of
  pins and knows what each means) in place of the 25 role tags (~220 uses); the scatter and repeat nodes use them first

### Large (a week or more)

- Remove the remaining `extern` uses (104 in src .c files): a module calling a later module's function through an
  `extern` means the code is in the wrong module or the wrong order. Move each function to the module that owns it
  (or the call to a later module, an observer there), so the include order (src/modules.c, each _.c) is enough and
  no `extern` is needed
- A player's canvases (CanvasLink is many since 2026-11-20: its own, and while paused the shared one, huds
  pause_canvas.c): ~90 places take `zox_get_link(player, CanvasLink)` as "its canvas", flecs keeps no order for
  the targets; a helper (the canvas whose PlayerLink is the player) swapped in as files are touched. Input already
  walks all of them (ui navigation begin.c, interaction raycast.c); tst coop_pause checks the first is its own paused
- Body parts by entities, not SlotType ids: realm parts found by find_slot_type (23 uses), gear is by tag now (Hat,
  Shirt), and character_body_spawn_system's slot tree as data (parent, anchor, offset, part) walked once
  (doc/features/body_equips.md)
- Activated block states (a door open, later redstone power) to an activation octree a chunk, out of BlockDatas,
  which keeps data that doesn't change (directions, filler offsets): doc/modules/blocks.md "Planned"
- Locks on every VoxelNode setter and getter
- Listeners for several events: the game's state changes (modules add to prefab_game's listener), options; could
  replace many systems
- System timings off the system entities: a profile entity (a dataset) holding them
- Text as ascii, not our custom glyph indexes, so strings and text data mix easily
- Inputs need rebindable input actions. An action entity carries the existing button state; binding entities link it directly
  to each physical key, button, stick or finger that drives it. One ordered input layer derives action state from those links,
  and gameplay reads the action rather than a device-specific key or button. Keep actions and bindings in the player's entity
  data, with no global binding arrays or callback lists; key events can then observe the action's transitions as well as the
  physical zevice's
- Movement inputs apart from the move system: players' devices and npc ai write one move input on a character, one
  system moves them all by the same rules; tests read no real devices and set that input. Discuss first
  (doc/plans/poly_terrains.md, Later)
- Physics adds forces, never sets velocity or rotation (doc/modules/physics.md, the rule, 2026-11-28):
  - mouse look by torque: the option is in (setting "Physics Turn", tst physics_turn), to play test
- Third person camera orbits more naturally (2026-11-28), as Mario Odyssey's: it swings round behind the
  character as it runs (lazily, not snapped), the stick or mouse takes over at once and keeps the view where it was
  left, it leans ahead of a turn and pulls in out of walls; now it orbits only by the mouse (controllers3/sys/orbit.c)
- Block voxes from models into blocks: a block links its model and is tagged, no models module code needed
- Merge the voxel mesh builders (colored voxes and terrain): one side octree build, one face build, uvs and ao each
  a pass of their own, uv placement a separate system (the Big one under Models and Vox)
- Greedy meshing for terrain (vox models done 2026-11-26, doc/plans/chunks_refactor.md phase 5): a big task, steps 5
  in [chunks3.md](../modules/chunks3.md) (Greedy meshing): textures repeating inside a merged quad (a tile's uv by
  fract, or a texture array), then lights (bake a face's 4 corner lights into its key, or relight by position), both
  meshers (cpu grid, gpu); measure perf_terrain, dig_light, lod_light_flash
- The shaders and element render system reworked
- Refactor generation to use nodegraphs
	- textures
	- block vox models
	- flesh out node processes to have more functions, using observers and nodes
	- write more tests to maintain this
- Clean up the module organization: features in the module that owns them (doc/engine/architecture.md "Code goes
  where it belongs"), folders as the coding standards lay out (com, pre, ins, fun, eve, sys, tst), no reaching into
  another module's includes for load order
- Move third-party sources such as Flecs and SDL to our own forks included as git submodules. This preserves local
  patches with normal history and lets us prepare upstream pull requests from the same checkout, replacing the current
  downloaded-source plus patch-file workflow
- Poly terrain chunks: the island in tiles, each its own mesh, culled and later lodded, so maps can grow past 512m;
  gpu meshing after, if building them shows in a profile (doc/plans/poly_terrains.md, Later)

## Engine-wide

### Consolidating components

874 components declared (2026-12-21). Groups that hold the same kind of data under several names, each to one
component (or one plus a tag that says which), when its users are read and agree. Live use counts beside each.
Merge only where the meaning is the same, not names alike by chance.

- Colours: `ElementFillColor` 22 / `ElementOutlineColor` 29 beside `FillColor` 97 / `OutlineColor` 72, also
  `FontFillColor` 25 / `FontOutlineColor` 14 and `SelectedFillColor` 24 / `SelectedOutlineColor` 17: one fill and
  outline pair, the element, font and selected kinds as the entity they're on or a tag
- Disabled flags: `Disabled` 221 beside `ButtonDisabled` 8, `ClickDisabled` 20, `ItemListDisabled` 8,
  `PickupDisabled` 11, `StatDisabled` 5, `BuildDisabled` 33, `CollisionDisabled` 17: tags each (states.md), or one
  `Disabled` where the entity's kind already says which
- Font sizes: `TextFontSize` 50, `TextFitFontSize` 22, `ElementFontSize` 14, `FontSize` 6, `PanFontSize` 6
- Shapes: `Shape2Size`/`Shape3Size`, `Shape2Scale`/`Shape3Scale`, `Shape2MemberLinks`/`Shape3MemberLinks`, 2D and
  3D kept apart only by name
- Times: 22 `*Time` components (ActivateTime, CooldownTime, WarmupTime, SwingTime, HoldTime..) and the timers
  (`ChunkMeshTimer`, `NavigatorTimer`, `PlayerStateTimer`, `TimerTime`): a shared time or timer where one entity
  never holds two
- Dirty bytes: ~30 `*Dirty` components beside core `Dirty` (states.md events): event tags, the ones in Priority
  first
- Links: ~20 `*Links` lists and ~150 `*Link`s, some naming the same relation by owner (Chest*Link): relationships
  where flecs can say it (ChildOf done)

### States, events and tags

**Frame based waits to events** (exact, predictable, faster tests):
- tests wait a fixed number of frames, or guess when things finish, instead of a done signal (Initialize removed,
  Generating gone)
- delay events: item icons baked one second after, a menu opened a frame later (delay_event(..., 0.01)), quest
  nodes ending after 0.05 seconds; observers and events instead

States, events and tags, by doc/engine/states.md (nf tags and observers for events, systems for heavy work, fewer tags;
profile each, systems and observers counted together):
- texts' dirty: keep the core Dirty / Update (doc/features/core_dirty.md option 1) until texts show in a profile's
  "moved most", then their own pair and a non fragmenting core Dirty (option 2)
- the game and player states together (GameStateDirty, PlayerStateDirty: a 3 frame machine, tags made the game clean
  up before the players saw the end): tag states (Paused, Playing..) with observers, the guard as its own step
- the action timers (ActivateBegin, WarmupState, Activate, CooldownState, TriggerActionA/B/E, ActiveActionDirty):
  are they steps, or tags with times
- Select's pair (tooltip_select_system needs a system tag) and Begin / End / Exit (model node systems, heavy): keep,
  or one fragmenting tag removed by a phase end system
- a grid laid out again when its elements change (only at spawn now)
- dead commented systems: find and remove the rest (5 removed 2026-11-21)

- A tag for not raycast or navigated to (Invisible a tag since 2026-12-21, done.md): a window's tabs
  (ui/windows/ins/tabs.c) hide theirs with Invisible for now

**Byte states to event tags** (the way: an event tag added and removed instead of a byte set, a system removing
it, an Update variant tag the update systems read as a [none] term)
- GenerateTexture done (2026-12-13): a GenerateX tag per generator, core `Generating` (non fragmenting) while busy
  (`generate_begin`, `generate_end`); GenerateRegion done (2026-12-22, a work tag a module and GenerateCounter);
  GenerateTunk, GenerateChunk and GenerateRealm done (2026-12-22, the same)
- PlayerStateDirty, ActiveActionDirty, ChunkLodDirty (a byte); the other dirty states are in Priority
- A generic Dirty tag, used by stats
- Initialize a non fragmenting tag, removed at the frame's end

**Reactions to events, not systems**
- Tooltips: events, not systems (an event holding several functions)
- Settings spawning: InitializeEvent on the app (see Prefab events to observers above)
- Sounds: pickup_sound_system, land_sound_system
- Input actions: the pause key (player_pause_system)
- FindNeighbors triggered on spawning, for neighbours already there
- No state systems: event components with listeners

### Links and structs

**Remove old links**
	- BlockLinks (lookup table, voxel value - 1 is the index)
	- BiomeLinks (lookup table, biome id is the index)
	- Still zoxc_entity, need a decision:
		- Target, ActiveAction, Clicker, ClickingEntity, WindowToTop, GlyphPrefab
		- not links: ComponentTarget, TaskbarWindowID (component ids), EventInput/2 (event payloads), DungeonWallType
	- Indexed arrays (order matters, not links): ModelLods, Chunk3Stack, ChunkNeighbors, Chunk2Neighbors, CombineList
	- ChunkEntities (reverse of ChunkLink, could become links)


**Voxel Links Side Table**
- VoxelNode reuses `ptr` for children or an OctreeLink (type 255), so every octree function must check the node type (`octree_children` helper)
- Idea: move links out of the octree into a per chunk table keyed by position + depth, then `ptr` always means children and every octree function is generic
- VoxelNode could drop its `type` byte (stays 16 bytes from alignment anyway)
- Cost: a table lookup to get a voxel's entity, instead of the octree walk
- History: links used a table before and were moved into the octree, as the table had speed issues. Benchmark (stress test) before trying again

**Shared chunk data by hash (idea, 2026-12-14)**
- chunks (and tunk maps) with the same contents share one copy, found by a hash of their data (a flat field, a sky
  chunk, an ocean's), instead of each its own: less memory and generation
- needs its own heavy testing (edits copy on write, hash collisions checked) and perf checks; it changes saving and
  loading too (io: a shared copy saved once, or each chunk its own)

### Cleanup

- Settings and tuning values as entities, not c globals (2026-11-27): i.e. the sun's defaults (sun_day_length,
  sky_night_tint in src/sky/fun/sun.c) and the render_ globals. The old ecs kept settings in global entities; Unity
  has better helpers (ScriptableObjects, singletons). Needs thought: how a system finds them (a singleton
  component, a link from the realm or app), how they're edited and saved, and what stays a plain const
- Settings in set/_.c folders and files everywhere, faster to find and test
- Folders under src/_ with few functions folded into src/_/fun/<name>.c
- Prefabs spawn their children too
- The import modules in a module of their own, built only for the engine's workflow (another define)
- The games (zoxel, zixel..) a git project of their own, apart from the engine?
- No flecs hooks: everything in flecs pipelines, observers for reactions, so it's consistent and easier to debug
- Cameras: a child stream point attached to them, not extended cameras
- Maths: quaternion_normalized sets w to 0 (unused, remove it)

**Modules and names**
- SDL a module again, adding onto the App prefab and its events, so glut or others are easier (sdl, glut, glfw and
  headless wrapped, maybe in core)
- Rename Cubes to Geometry; Rendering's mesh parts to Geometry too
- The Texture tag from rendering to textures: gpu code wrapped in graphics, textures done before rendering
- LayoutSize renamed PixelSize, with ScreenSize, in core (generic)
- ui grids named ui_grid (the datagrid uis: items, skills, crafting menus)

**Links over components**
- Links between entities as pairs, not components
- ChunkEntities as links
- Zevices: their parent, not DeviceLink
- Camera datas gone (main_cameras, ui_cameras)
- A finger entity spawned while a finger is down, not set

**Spawning**
- Settings spawning: back to hooks, or observers (Prefab events to observers above)
- Vodes' spawn code cleaned up; no struct in spawn_block_vox_meta
- No user macros for user data: reuse their prefabs and add tags; spawn_window, spawn_user_grid in those uis
- Sand, wood and stone into biome blocks

**Timing and order**
- No random delays: timed state changes instead
- Terrain loading and finishing overseen by the game state, not player events
- List uis repositioned in a system when their children change

**Other**
- Damage out of the melee system, a DamageQueue on the terrain chunk (see the block damage items above)
- Raycasts compared by priority: solid blocks, characters, then non solid blocks (grass)
- Shape type and centring part of painting: the fill system with a different byte for checks
- Model lods as one model, a mesh per lod
- Nodegraphs linked from the realm (NodegraphLinks); soil and blocks' models and textures from nodegraphs
- Docker libraries apart from the regular ones (a docker flag in build.sh for docker.sh, its own libs folder)

**transforms2**
- A matrix path for entities with `Position2`, `Rotation2` and `Scale2`. Keep `DisableTransform` filtering and let
  `Scale2` take precedence when both scale components are present.
- Extend `transform2_matrices` with a rotated, nonuniformly scaled entity and verify its matrix against a known point.

## By module

### Sounds and Music

- Realm instruments done 2026-12-22 (done.md, stats/sounds.md): each note resampled from its instrument's base sound.
  Next is [sounds.md](../plans/sounds.md) step 3 on, a review first. Left:
	- the main menu's theme has no realm, so it still generates by the old functions (~41ms slowest frame, release)
	- a base sound holds its worker for a frame while the realm generates, up to ~90ms (one sound isn't split)
	- voices synthesise each syllable (step 7), noise and vibrato as a pass while playing (step 5)

### Old trial worktrees (2026-12-21)

- Their folders are gone (2026-12-23), the branches kept. Audit, then keep or drop: xr-grip-turn, xr-ghost-hands,
  trial-mesh-pools, links2, trial-gpu-occlusion, swatch2, nodes2: what
  each holds that master doesn't (git cherry master <branch>), anything worth a plan, then removed

### Terrain and Chunks

- Vox model chunks and terrain chunks do the same jobs two ways (a code read 2026-12-21; face counting and the gpu grid
  fill are merged by doc/plans/model_grids.md). Why: coloured and textured chunks share one code path wherever they
  can, so a change can't fix one and leave the other stale (2026-12-21). Most code first:
	- cpu face visibility: build_colored.c's node pyramid walk (is_adjacent_all_solid, build_voxel_faces_*) vs
	  build_grid.c's byte grid (voxel_grid_fill, voxel_grid_shows): colored onto a grid with per-cell sides (~150 lines)
	- the meshing compute program owned twice (vox_gpu.c vox_gpu_mesher vs lights3/sys/gpu_mesh.c chunk_gpu_terrain),
	  compiled twice, two dispose and restore pairs (~50)
	- gpu restore resets vox meshes twice (gpu_restore_vox_gpu vs gpu_restore_gpu_meshing), correct only through the
	  "no command, room 0" case in vox_gpu.c (~20, an ordering risk)
	- buffer room vs gpu_mesher_grow; vox_gpu_count_system vs chunk_gpu_mesh_count_system (gpu_mesher_counted inlined);
	  the per mesh mesher setup; vox_gpu_budget_turn vs zox_sys_budget
	  (~70 together)
	- neighbour voxels and locks gathered three ways (build_grid.c, zox_octree_neighbor_locks, fetch_nearby_voxels)
	- material and hides tables: vox_material_table vs get_block_materials, the hides loop three times (~20)
	- the cpu mesh upload: mesh_update_characters3.c vs textured_upload.c (~20)
	- arrays to mesh components, copied four times; the colored copies don't free the old arrays first (the leak
	  build_textured.c:259 fixed: check)
	- corner AO (ao27.c) vs smooth vertex light (build_smooth.c): the same corner rule, a consistency risk
	- terrain only: capture_test_mesh_border vs capture_test_gpu_mesh_border; build_textured.c's solidity table that
	  nothing reads, a copy of update_light_solidity
- Flying's slowest frames now: new tables while streaming (16%), coloured chunk meshes (9%), tst perf_fly
- Streaming spawns chunks from the terrain, not the chunks; lods still set in chunk systems (multithreaded)
- No trigger system for lods: the stream systems update the neighbours of chunks that change (faces stay between
  lods sometimes)
- Terrain chunk refactor:
	- gpu spawning in the mesh initialize systems; the frustum counts sub meshes; a chunk's bounds apart from its mesh
	- systems: GenerateChunk, GenerateSides, generate mesh (children); new: chunk_mesh_spawn_system,
	  Chunk3MeshTrigger2System, Chunk3TexturedBuild2System, Chunk3Sides2System, chunk_mesh_slow2_system
	- next: sides a stage per material (Chunk3Material, a sub entity of Chunk3), a second block with a lava material
	  to test it
	- lod mesh entities, not one chunk mesh: switching lods fades the meshes in and out, a mesh enabled as it fades
	  in, disabled once faded out (next.md, Terrain)
	- the vox test spawned without a renderer, a child renders it (the mesh builders refactored for it); a terrain
	  chunk the same, its systems fixed for it
	- meshes only spawn for chunks with visible faces (not air, materials a side > 0)
- Chunk processing: finer lods first; lower lods processed double, counted by points a depth
- Update groups: a chunk updating joins its neighbours' group if they have one, a push waits until the group's
  chunks are done, so updates go in groups without checking every chunk of the terrain
- A better slow chunk system: a queue on the terrain, chunks removed from it as they finish
- New chunks queued so they don't lag: the stream system only spawns them (~256 position checks a frame), tunk lod
  updates in other threads; only if still lagging with the new stream systems
- Chunk depth 5 at double scale (32x32x32)
- A block dictionary in chunk data (its block ids to the realm's), so saves stay right after the realm's blocks
  change; local chunk lookups for block indexes
- ChunkNeighborSystem: a new chunk added to its neighbours on init, found from the terrain's dictionary on spawn
- Colour uploads for chunk meshes back (MeshColorsDirty)

### Generation, Biomes and Regions

- Consolidate structure placement in generation: trees (vegetation_draw_tree), town walls, homes, roads, dungeons
  each place a shape and clip it to the chunk drawing it, the same pattern written again each time: one way to
  place a structure (where, its seed, its bounds) and draw a chunk's part of it, with one across chunks test
- Tunk generation lags (height_map_system): far land with no chunks gets coarse maps alone (they can be made alone now)
- Block generation lags on realm load (on the arm machine)

### Blocks

- Blocks onto the realm, biomes picking theirs (decided 2026-12-23, each realm to feel completely different):
	- [x] the blocks biomes make today are the realm's, a biome links those it uses. 255 blocks a realm (BlockIndex is a byte),
	  25 a biome leaves no room for more biomes
	- [x] families made from the realm's seed: grounds (a soil and its grass), stones, sands, trees (wood and leaves), about 8 to
	  14 each, their colours and the climates they suit seeded
	- [x] their node graphs seeded too: a motif each, its second and third colours by the theme's links
	- [x] a biome picks one of each: nearest its climate, its colours going together, less often one another biome has. No two
	  biomes the same ground and stone; its sky from what it picked
	- [x] 12 to 18 biomes a realm, their climates spread apart, plants and hills from the climate
	- tests by data: every biome a full set, no two alike, none far from its climate, under 255 blocks (tst realm_biomes)
- Block spawning split into biomes and modules
- BlockLinks from the realm, not global voxel indexes
- The block graphs' file level variables (36 `entity block_graph_*`, models/ins/block_graphs.c, blocks/ins) into ECS: children of
  the realm found by their block
- spawn_block_vox_meta without structs, then the last spawn_block_vox calls gone
- Base blocks (stone, bricks, soil, sand) as blueprints (models/ins/block_blueprint.c, as the gravity cube)

### Models and Vox

- Block vox generation systems (i.e. bricks_model_generation_system) and models (soil, stone) as node graphs, so
  functions are reused
- One vox model with several renders under it: now 5 models spawn and regenerate every time; a model's meshes
  as children (the vox colour builder using the parent), all its chunk meshes generated from it
- The Big one: vox and terrain share the ChunkSides code: vox meshes built outside the vox, uvs apart from faces so
  both build meshes the same way (uvs added for the textured one)
- MeshDirty as a bitfield per data (mesh, uvs, colours..), kept by the systems uploading each, centralized in
  rendering so the work isn't repeated
- Multi chunk characters, their updates lag (see next.md Future, Multi Chunk Models): max depth 4-5 for build times
- Model nodes: their kinds are tags now (`ModelFillNode`...), but each system or observer still takes every model
  process's Begin and checks its node's tag (sys/fill.c, colors.c, size.c, eve/mutate.c, traces.c)

**Nodes**
- Nodes split up, one small task each (approved 2026-12-24):
	- [ ] models: the first solid voxel in from a face found once, for rune and traces (each has its own)
	- [ ] models: a box's 12 edges a shape of shapes3, the gravity cube's neon edges one fill node
	- [ ] models: rune's glyph apart from its stamp on a face (after the first)
	- [ ] models: leds light every Nth voxel, moved on by the frame, of the shape they're given (after the second)
	- [ ] textures: the gradient a node of its own, out of fill shape2
	- [ ] textures: a region node (shape, inset, width, corner) read by fill shape2, gradient, bevel, noise and border, the
	  frame graph's shared (after the gradient)
	- the same output each time: gravity_cube_model logs its voxels' hash, texture_graphs compares pixels
	- traces and wfc stay whole, each does one job
- The colour node: hsv limits (like the size node's), and a reference name the fill node uses instead of set
  values

### Characters and Npcs

- Npc spawning: faster, and closer to the player (fewer npcs for now)
- Characters: the vox model and mesh as children, not on the character
- GenerateCharacter states as a byte
- Characters loaded by a system with a load state; streaming apart from character positioning
- A CombatState on characters

### Bodies and Animations

- Tweens: an AnimationEndEvent (a function, like StreamEndEvent) called when one ends, AnimationDeletesTarget becomes
  one handler of it (ui_pop_out passes a delete), anything can react to an animation finishing
- ChunkSize as a byte3

### Combat, Skills and Stats

- Damage system refactor: more streamlined (one path from a hit to its damage, its sounds, its effects), with a stress
  test for big npc battles (many npcs fighting at once: damage events, frame time, nothing lost or doubled); the
  punch only one way damage is added

### Items and Placing

- The craft ui as the normal item ui, no crafting user reference
- Item drops from terrain in the same pipeline as the others (fewer sync points)
- OverlapEvent to an Overlapped state, with a system in items

### Quests and Dialogue

- Dialogue spawned with each character type, in the realm's character spawning (one place)

### UI and Huds

- disabled elements as one reusable state: ClickDisabled blocks clicks but has no look; the grey is picked only as a
  list toggle spawns (SpawnListElement.disabled, i.e. an unsupported setting), never updated after, and sliders,
  buttons and icons can't be disabled. An observer on ClickDisabled greying any element's fill and font (and back)
  would make it the one switch (ask first: how elements get their colours)
- Layout positions recursive, so a layout updates in one frame
- Every ui shader using transforms, as the render texture does
- Uis centralized: now spread through state events (the screen fader is in 3)
- The taskbar as entities, the mirror ui's button there (easier to add)

### Map

- Maps laid out as a grid, not positioned by hand
- The camera's Z flipped, the maps ui's flip hacks gone

### Rendering, Lights and Cameras

- Plain gl buffers still kept in globals, remade by gpu_restore hooks: the line instance buffers (lines3),
  the 2D textured square mesh (rendering2); could be mesh entities
- grass meshes: a tall grass block is 18k triangles at full detail (tst vox_instances_stress --gpu --release logs
  it), each stalk voxel its own shade so no faces merge; one colour a stalk would let its sides merge into a few
  quads (to decide first: it changes the grass's look); greedy meshing plan: doc/modules/chunks3.md
- Cube lines (cube_line_render_system) and quad lines still draw an entity at a time: instance them too (gizmos)
- MeshColorsDirty checked as MeshReady is (a MeshColorsReady), fixed in light3_build_system
- Texture generation by node graph and node process
- The camera's transform worked out before it's uploaded, not in the vertex shader
- Line instancing (easier light tests too)
- Mega chunks again: 4x4 chunks culled first by the frustum and bounds (a quicker sweep)
- Rendering in the rendering module: particles, bones, chunks (linking their material)
- Destruction hooks (MeshGPULink..) as observers, not destructors
- The icons converted to bmp
- Culling by raycasts against the terrain: chunks hidden behind mountains

### Gizmos, Debug and Tools

- Refactor Manual Tests into app-owned ECS definitions with explicit actions for engine state changes.
- Refactor Cheats into app-owned ECS definitions with player and realm prerequisites.
- Debug options moved into gizmos: transparent meshes, render bones, paint bone weights (paint_weights), disable
  npcs
- DoubleDataMax (system timings) on its own entity, with a system link

### Editor

- Virtual list scrollbar drag: one walk (it counts the rows in one pass, then walks to the page)
- Game level build defaults: a game sets its own (zedit keeps logs and entity names in release: its hierarchy and
  inspector show #ids without them), then bsh/tools/zedit.sh goes; zedit
  logs "Game has no skybox" at boot (an editor without a sky: not an error)
- Shared ui textures: spawn_image clones its texture per image (clone_texture_data), so every fold arrow, icon and
  item image uploads its own copy. Let images link one texture instead (MeshTextureLink to a source with the
  TextureGPULink), without a per element lookup every frame in element_render_system. Measure gpu buffers and
  frame time before and after, test it (icons, items, fold arrows)

### Saves, Realms and Game States

- Transforms saved by states; options saved to disk from a system when they change
- Player states: disables instead
- Game states: one state machine for games, controlling all players centrally; GameStateTarget gone; modules
  hooked in by a listener event
- Realm macros gone, systems by state instead (RealmItemsSpawnSystem..; clear can stay a macro)
- Realms by node graph
- Files loaded on boot, not per realm
- Realm links components gone, children instead

### XR

- Get a stable 11.1ms worst streaming frame for Quest 90, at near 4 / far 16 without reducing detail. The desktop
  proxy's baseline worst frame was 19.3ms: 12.4ms systems including gaps, 5.9ms Flecs merges and 0.2ms remaining work.
  Within systems: GPU grids 3.2ms, GPU upload/dispatch 1.3ms, light flooding 1.2ms, and other systems/gaps 6.7ms (the
  largest gap, 2.6ms, is included, not extra). The merge had 2,095 adds, 570 removes, 94 sets and 16 new tables, mostly
  BuildMesh/MeshDirty; observer time is already included in merges and worker spans can overlap. Target the combined
  other-system/gap and merge costs, not GPU grids alone. See doc/engine/experiments.md for rejected approaches.
	- the Edge2 headless proxy (2026-12-04, doc/stats/metrics.md): slow frames are many budgeted systems spending
	  at once (budgets are per system and thread, nothing bounds their sum) plus BuildMesh merge bursts; a fixed frame
	  deadline starved loading, skipping the lod start neighbour rebuild settled steps 34% faster with half the frames
	  over 11.1ms but drew hidden faces and seams (doc/engine/experiments.md)
	- done 2026-12-04: the first-reveal hidden faces fixed (border heal), the lod start rebuild gone: 45% fewer
	  frames over 11.1ms on the Edge2 proxy, P99 and the worst frame not lower yet (doc/todo/done.md)
	- next: a deadline that scales
	  with the device (a share of each budget always spent); fewer root visits in the transition scheduler (~40 per
	  commit, each re-collecting its group and re-reading six voxel faces, ~92 border invariance reads a commit); the
	  ownership check (`chunk_transition_owns`, six neighbours of every swapping chunk every frame) is most of the
	  transition queue's ~1ms a frame, not its walk over the terrain's chunks
- The body following the head (`xr_body_turn_by`) by a torque, not setting its rotation (doc/modules/physics.md), keeping
  the view still (`xr_body_room_turn`)
- 2 XR eye entities as cameras, with XRRender systems
- UI consolidation (2D and 3D from the same code, doc/modules/uis.md), each removing a 3D-only copy:
	3. one "under the selected ui" tooltip rule: tooltip3_follow_system (3D) and tooltip_position_system (2D)
	- check the size after each: bash bsh/tst.sh code_stats (baseline doc/stats/code_stats.txt)
### Tests

- Vulkan (the flagship) for the gpu and restore tests, after the module test pass: a test declares its backends
  (zox_tst_set_backends, opengl by default); `tst.sh module_builds` also prints `rendered_vulkan` when a module's app
  test declares vulkan, CI's module isolation job installs `deps.sh --tests --vulkan` and runs `tst.sh all --module m
  --vulkan` (lavapipe); full-app ones (gpu_restore) get a vulkan shard of their own. The readbacks (texture_restore's
  framebuffer read, gpu_restore's live counts) become zox_gpu_* per backend, as zox_gpu_read_screen is
- Give each top-level `tst.sh` invocation its own shard/result root (or lock the shared one): a full suite and module
  isolation run currently both write `tst/shard_*` and `tst/results.tsv`, corrupting the aggregate output when concurrent
- Make correctness independent of host speed: wait on readiness/state and evaluate simulated time, not frame counts,
  wall-clock durations or performance thresholds under parallel load. Keep benchmark timings as metrics or controlled perf
  runs. The 16-way run exposed this in animation/combat assertions as well as instrument generation; fix the assertions'
  clocks rather than weakening their observable checks or merely enlarging timeouts. Finding them by a model report
  overflowed its context twice (2026-12-21), so list them with a bash tool instead (grep tst checks for frame counts and
  get_time_ms), beside bsh/lint/systems.sh
- Shorter test times: the slowest first, the void or few entities; the latest results kept in doc/stats/results.md to
  compare
- Test realm: tests make their own data, not the game's (doc/engine/coding_standards.md)
	- a realm of a few hand made blocks (bricks, one plant) and one npc kind, no generation stages: the player's
		character spawned on the test level (_/tst zox_tst_level_setup) still waits ~12s on the game's realm
		generation (biomes, models, items, characters, quests, music; gam/zoxel/sys)
	- terrain_collisions builds its realm by hand already; player tests need autostart's new game to take it
	- then npc_glance and the npc tests spawn the test's own npc, not the realm's generated humanoid
- Void tests (2026-11-22): tests that don't need terrain run with the player's character in the void
	(zox_tst_void_setup, controllers/tst/void_player.c: no game or terrain, the body alone): held_view, guard_pitch and
	free_roam_pose do; move the others that only pose or animate the body, hold items or open uis
	(i.e. eat_swing, held_item, held_block, bone_rebuild, head_camera, the ui and stats tests) to save
	their wait on the terrain
- More tests on the test level (zox_tst_level_setup: flat, one chunk far, no towns, plants, block voxes or
	streamed npcs), or no game at all: npc_attacks, the furniture tests (a ray from a fixed point, not the
	player's), head_camera, the quest and stats ui tests
	- on it now: npc_glance, npc_attacks, npc_leash, head_camera, pickup_pop, the quest, stats and held item tests,
		clothes, bone_rebuild, gizmo_owner, player_respawn
	- not yet: block_vox_hits and furniture_rotation (they want block voxes), quest_dialogue (the app closed)
- tst body_views (src/equipment/tst/body_views.c, a character in the void, bash bsh/tools/body.sh): any character kind
  (zox_tst_model=<name>); for debugging animations: walk, swing, raise an arm, a screenshot a few frames apart (a
  strip per view)
- Faster quest tests: few entities, the realm's children spawned by hand, a world of their own

## Optimizations
Performance work: measured first, compared after.

- the 780M runs zoxel at its lowest clock (800MHz) on auto power management: perf_idle 197 fps, 389 when something
  raised it (doc/features/outlines.md, Perf). Find why the driver doesn't clock up (the frame waits on a sync? too little
  gpu work a frame?), it halves the frame rate and the lows
- Steady 120 fps (8.3ms a frame), streaming too (vr): tst perf_terrain, its stream's frames over 8.3ms and profile
	- far 32 (2026-11-21): ~75 to 80 of ~1000 stream frames over 8.3ms, 10 to 11.5ms each: ~6ms of many small
	  systems and a ~2.5 to 3ms merge (that frame's table changes), no one system spiking (the stream sweep was 6.6ms,
	  spread over frames now)
	- the build chain's tags (BuildChunkSides, BuildMesh, MeshDirty, ChunkLodDirty, ChunkUpdate, FindNeighbors):
	  400 to 600 table moves a frame, most of the ~0.85ms merges and ~0.35ms observers an average frame

### More

- Atomic LOD border revisions (doc/features/voxel_meshing.md, doc/stats/metrics.md): far 24 on the 780M now meets 3ms
  worst transition (2.1/2.3ms), with 138,678/138,729 `BuildMesh` additions against non-atomic's 134,821 and mean settle
  1.776/1.785s against 1.611s. `stream_seams` passes all four CPU/GPU and OpenGL/Vulkan combinations.
  - Initial load is still 10.197/10.339s against the control's 4.061s: profile first reveal and reduce that remaining
    work without weakening atomic borders. Worst whole frames are 24.06/24.28ms against 18.41ms; stable 144fps is not
    achieved. Compare every change with non-atomic at the same seed, backend and settings, not averages alone.
  - Shared outliers do not belong to atomic scheduling: app_gpu_end 55.1/57.5ms, region towns 16.3/15.9ms and gpu
    meshing 9.0/10.0ms. Profile for attribution, use unprofiled runs for comparisons.
  - Android Vulkan still needs an on-device check. No device is attached over adb; a local Waydroid route must prove
    Android Vulkan support rather than software GLES, or use the localsend/nightly device loop.
- Beds and doors (two blocks a side, 64 voxels, a depth more than a block): their first mesh build made frames a
  second long in a debug software test (tst block_vox_hits, 2026-11-16, npcs held 8 physics frames took 8s). Measure
  in release on the gpu (perf_fly near placed beds); if it spikes there, build their lods off the main thread or
  once a realm, as blocks' models are shared
- Frame spikes, what's left after the chunk crossing lag (48 to 145ms, now ~20ms release on gpu, done.md):
	- spawn bursts are the worst frames (merges 46ms, observers 47ms, debug): names (435 a frame, flecs indexes
	  (Identifier,Name)), PreInitialize and Initialize (each new entity moves 4 times), 3D label layout dirties
	- DataUpdate 11k and TextureDirty 5k a run, what follows the dirties
	- block decor and vox instances are ChildOf a chunk (a table per chunk), npc ui still a child, link it instead
	- empty tables: deleting them (ecs_delete_empty_tables every 5s, tried 2026-11-15) halved perf_fly's frames
	  (6000 to 2600): most are states entities pass through, deleted then made again (each new table runs ~380
	  observers, one a cached query). Fewer states (tags added and removed as events: BuildChunkSides 40k moves a
	  flight, BuildMesh 33k, MeshDirty 23k) would be the way, but those tags keep queries idle (below)
	- lod meshes as non fragmenting children stalled terrain generation (perf_stream), still ChildOf, find why
	- move other heavy systems from process counts to zox_sys_budget
	- tst tables_stream (guarded at 300 tables a step), perf_stream, perf_fly
- Where the cpu goes flying (2026-11-15, -O3 with tests, gpu, far 8, seed 666, ZOX_SAMPLE_ALL: every thread):
	- 66% in workers, 34% the main thread; ~25% of all of it is flecs walking queries (ecs_worker_next 13.5%,
	  ecs_query_iter 10.7%, flecs_query_is_trivial_cache_search 6.5% on its own: each of 16 workers walks every
	  table a system's query matched, empty ones too), ecs_has_id 6.8%, alive checks 6.4%, ecs_get_id 6%
	- octrees are not the cost: chunk_sides_system 8.2% (build_sides_dig 3.4%), flood_light 1.6%
	- ~6000 frames in 20s; frames over 25ms: 173, then 94 to 111 with bones, the combined vox and the renderer
	  child non fragmenting (tables in them 2849 to ~2000). What's left in them: app_gpu_end_system ~10ms (the
	  swap, top system in 102 of 111), merges ~7ms
	- the event tags stay (2026-11-15): they're there so queries idle on nothing, for larger draw
	  distances; the gpu swap goes down with vulkan
	- next: systems that mostly idle on fewer workers, the vox lod meshes and bake textures still ChildOf (33 and 42 tables in slow frames), quests and
	  dialogue pairs a npc
- greedy meshing for terrain: see Refactors (vox models done)

### Ideas

- Nodegraph shape groups: let a group own related fill, cutout, paint, and hollow-mask nodes and their shared fitting
  data, instead of apparel functions managing long parallel lists of individual fill nodes. Connect the group's data
  into its nodes so garments and other models can describe regions and volumes more directly. Follow-up from the
  apparel `MaskOctree` and `ModelHollowNode` work; not part of the initial bone-fitting fix.
- 3D uis: canvas3_render_system gathers and sorts each canvas's elements every frame; keep the order on the canvas,
  rebuilt when its children or layers change (doc/modules/uis.md)
