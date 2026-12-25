# Engine
Networking, platforms, devops, tests, tools: features to do, by module. The near queue is in [next.md](next.md).

## Local Coop
- The second camera only in game, for the second player (and its inputs)

## Networking
Rooms on the lan, how they work: [engine/networking.md](../modules/networking.md), done so far:
[plans/networking.md](../plans/networking.md). In order, towards playing a whole game together. Each in the net/ sub
module of the module that owns it, with a two process test (network_pair) where it crosses machines.
- Load the host's chunks: a client asks for the chunks the host has edited or saved (Edited, its chunk files), the
  host sends their octrees (and block datas, actives) in pieces, reliably; the client uses them instead of generating
	- a saved realm hosted later: its edits from before are in its files, not the room's edit log (chunks3/net)
	- the block table's hash in the welcome: a client with other blocks (or other block indexes) doesn't join
- Block activations (doors, gravity cubes) shared as edits are, once they're on a queue (refactors.md)
- Leaving: a client told the host closed the room or was lost (a toast), back to the main menu; the host told who
  joined and left
- Peers' bodies: their names over them, fading in and out, their poses streamed (crouch, swing, what they hold)
- Chat: messages are reliable already (zox_packet_msg), a box to type in and a log to read them
- The realm's time and weather from the host (ClockTime), so day and night match
- Npcs from the host: spawned, moved and removed by it near any player, streamed to clients (who spawn none)
- Combat through the host: hits on npcs and players sent to it, health and deaths back, respawns
- Items through the host: drops and pickups decided by it (one player gets a drop), crafting and inventories stay
  each player's
- Skills and projectiles: their casts sent, their effects shown on every machine
- A client's character saved: where it was and what it carried in the host's realm (on the client, by the room's id,
  or on the host)
- A player joining a game in play: sent its npcs, drops and time, not just its edits
- Checks on what clients send: edits in reach, blocks that exist, a rate limit
- Rooms past the lan: join by an address, a relay or hole punching, room passwords, a player limit
- Bandwidth: transforms quantized and only when changed, only what's near each player (interest), batched packets
- Tests: a packet loss flag (drop a share of datagrams, reliable packets still arrive), three processes

## Args
Design and examples are in [Engine arguments and terminal commands](../engine/args.md).
- Finish the terminal HUD: a vertical scroll area and scrollbar for its logs, long output wrapped in the log's view. Its keys and the wheel scroll it
- After the keyboard input refactor: the terminal test drives the physical key binding and checks gameplay input is
  captured and looked up across realm changes (`terminal_args` covers app ownership, help, reply isolation,
  scrollback, Fog validation, rendering and persistence; `options_tabs` the migrated Options link)

## Devops
- Github actions: more targets in .github/workflows/build.yml (see doc/engine/devops.md): web, and a versioned
  release when a v* tag is pushed
- nightly without a rebuild: the latest master run where every job passed, its artifacts released (it builds
  everything again now)
- the pages repo mirrored on GitHub (deus0.github.io, GitHub pages), a backup if one forge dies:
	- each copy updates from its own forge's releases (play/ from its nightly, tests/ from its results), so neither
	  needs the other; Codeberg's tests/ comes from GitHub's results until Codeberg runs its own tests
	- one source for the page itself (index.html), pushed to both as zoxel is
	- the readme's badges point at one of them, switched if it goes
- Codeberg on its own, github's copies gone (.forgejo/workflows/build.yml), one step at a time, each job there kept within
  its runners' ~10 minutes and proved steady before the next:
	- first its runs faster: see that its caches are kept (ext, lib, inc/flecs, else SDL is compiled every run), time each step
	  (apt, libs, flecs, the build), a prebuilt image with deps.sh's packages, no apt-get each run
	- vulkan only there (2026-12-26). The phone's and the quest's apks are built on the side, unsigned: once steady, the signing
	  key in codeberg's secrets (ANDROID_KEYSTORE, ANDROID_KEYSTORE_PASSWORD, as github's) and into the nightly, then the copy
	  step goes
	- the engine's tests there (4 shards, 2026-12-25) steady over a few runs, then its builds wait for them as github's, and its
	  results make its own tests release
	- linux arm is cross compiled there and never run: try it on an arm machine
	- flecs, SDL and the image from somewhere besides github when it can't be reached (bsh/devops/flecs.sh, libs-download.sh)
- we should put zoxel.bin in a sub folder with the right lib files
- Fix x86 on arm builds
	- add ext/mesa compile to libs-compile.sh
		- builds libEGL.so and libGLESv2.so
	- link lib/mesa to linux-x64 in build.sh
    	- don't package Mesa runtime libraries
- Fix android on arm builds
- Remove the mandatory arguments on ./bsh/android/build.sh
- Make sure to tag docker libs properly as release
- Fresh checkouts (worktrees) build fast (2026-12-21, zoxai's doc/BENCH.md "A fresh worktree's first build": 301s
  to 35s once ext/ and lib/ were linked, SDL3 had been built from source each time): headers.sh runs twice in a
  build after a scripted task's own call (10s each: skip it when nothing changed), and 1-3 generated units miss
  ccache every build (~20s: a temp path or time in them?)

## Engine
- Dynamic modules ([plan](../plans/dynamic_modules.md)): hot swap games in the editor (a shared library it loads; flecs can't unregister components, a swap
	may restart the world), add and remove modules with an editor ui
	- [ ] One module of zoxel (`blocks`) built as a library and loaded at boot in place of the linked one, the game's tests the same
	- [ ] Loaded again while it runs: a test module's system adds 1, its new build adds 2, the world and its entities kept

## Platforms
- A glut build: glut spawns the window, every sdl call we use wrapped for it
- Steam release pipeline (`src/platforms/steam`), for the upcoming launch:
  - Build Linux and Windows Steam releases against the Steamworks SDK; fetch the SDK from an authorised private source,
    not the public repository, and compile with the Steam integration enabled
  - Add the Steam app/depot IDs and authenticated SteamPipe credentials as GitHub secrets; add SteamPipe builder scripts
    for the platform depots and check the generated config without logging secrets
  - Add a tag-gated/manual GitHub Action that builds the Steam packages, runs the normal release tests, then uploads the
    matching Linux/Windows depots through SteamPipe; publishing to the live branch remains a deliberate launch step
  - Verify through the Steam client on both platforms: boot and clean exit, user authentication, achievement unlock and
    cloud read/write; then finish the store-page, review, branch and launch checklist

## Tests
- CI: build the debug test binary once and upload it with its runtime files; all eight shards download that artifact
  and run with `--nobuild`, instead of each spending a minute or two compiling the same binary
- Small fixtures still needed for game soaks that were moved without a matching refactor (these are follow-up coverage,
  not completed optimizations):
  - `highways`: deterministic town/region links from every gate, without procedural region selection
  - `lakes`: lake bowls and water levels from hand-built height maps, without a generated world
  - `town_furniture`: generated home furniture placement rules and variants (not just multi-block geometry)
  - `menu_flow`: the complete menu lifecycle without starting and ending two full realms
  - `npcs_after_load`: loaded npc spawn zones and their characters, without streaming a distant wild area
  - `navigator_inventory`, `coop_navigator`, `coop_respawn_navigator`: the shared navigator, tooltip and respawn checks
    with direct canvases, including the second viewport, without a full game
  - `continue_game`: save/continue state without a complete game startup
  - `coop_pause`: two-player pause/resume state without a full realm
  - `split_screen_huds`: two direct canvases and their cameras, without a complete coop game
  - `touch_play`: touch-driven action selection and movement without a full realm
  - `xr_navigator`: the simulated XR navigator and viewport, without a full game
  - `network_pair`: direct host/client transform and placement checks without the long network soak
- Core allocated-component stress: extend arrayd_moves and queue_moves with more component combinations, payload
  sizes and table shapes, measuring Flecs' retained tables apart from leaked payloads. Allocation regression tests
  stay in core, not spawning high module game objects to measure them
- Character lifecycle: spawn a few characters, wait for BodyDirty to end and their skeleton meshes to be ready,
  delete them and check their descendants and gpu objects are cleaned up. No heap threshold: the core move tests
  own allocation regressions, this one the character hierarchy's lifecycle
- Streaming between chunks, reusable to measure its speed
- Wave function collapse
- Spawning a humanoid npc
- Items: a world item spawned to pick up, and the picked up item checked
- Dialogue text: each new letter's scale animated 0, 1.2, 1 over 3 frames; the glitchy first letter (likely its
  spawn) gone
- More ui tests, tabs too (simple and reusable)
- Models: every realm model spawned, in a grid; the model test swaps to a variant every 5 seconds to show them; a
  simple test spawning a vox mesh alone (by an entity reference); a mesh viewer ui from a chunk's data
- Characters: every kind spawned in a grid
- Editor tests: the ui shows the data as it updates
- A stress test with 100k terrain chunks, to try fewer states: a byte component (even one generate state in core)
  instead of event tags added and removed. The tags fragment tables (each new table runs ~380 observers, 20k to 40k
  moves a flight) but they let systems skip idle chunks entirely; a byte means every system checks 100k idle
  chunks every frame, so idle frame time may go up. Measure both at the high end (idle frame time with 100k chunks
  loaded, and flying) before changing anything (2026-11-15; numbers so far in refactors.md, Optimizations)
- Flecs tables in game: a test of their total (fewer tables, faster queries), in the src tst module over the engine
- Pipeline sync points checked
- Binary size: tst binary_size logs it, a budget by zox_tst_binary_mb (logs only till a number is picked)
	- needs: a budget decided; check the release build (bsh/build.sh, no --debug) carries no test code
	- try to reduce it, proposing bigger changes first
- Node and model tests
- `--nohud` for screenshot tests (the hud hidden), and a clear sky view (the player lifted, its body hidden: the
  camera in its head sees its hat looking up); then add tst sky_clouds (written, not added)
- Lights settle: after a block changes, its light finishes spreading within a few frames
- tst model_variants: one model from 16 realm seeds, screenshotted in a 4x4 grid of viewports, so similar objects
  can be made to vary more (every realm should feel unique)
	- like tst model_views (src/models/tst/model_views.c): realms generated one after another, a copy of the model's
	  mesh from each, a camera per cell filtered to its copy (CameraFilter, CameraRenderer), gray, --1080p
	- checks every cell drew, logs a variety score (pairs of cells that look different), fails if most look the same
	- bash bsh/variants.sh <name> -> tst/variants/<name>.png, like bsh/tools/model.sh
- Spawning a terrain chunk, as a test function
- Animated text
- Numbers that impress for readme.md: a test measuring the engine's capacity
- `bash bsh/tests/test.sh <name>`: finds the test in the modules' tst folders, compiles that file with zoxel's src and
  flecs, outputs a test to run
- 2D rendering tests

## Gizmos, Debug and Tools
- A skeletons gizmo in the "gizmos" ui: toggle the bones, their transparency, a face view to debug the meshes; F6
  toggles the bone debugs
- A mode showing block ids in item tooltips
- Gizmos: towns, houses, player respawn points, regions (their bounds, a big X through each)
- Chunk debugging:
	- an X drawn in a chunk once its mesh builds
	- lines at a chunk as things happen to it (a ChunkBeamDebugger entity): its voxels updated, its lights, its
	  render depth
	- a chunk visualization in gizmos (replacing the removed `ChunkDebugger`): the selected chunk's bounds and
	  position, NodeDepth, RenderDepth, ActiveDepth and its generation, lod, light and mesh state; its six neighbour
	  links and border faces coloured for missing, extra or internal and mixed lod faces; reusing the editor's
	  selection and gizmo drawing, debug only and cheap when off, with a screenshot fixture
	- select it: press F while aiming at a chunk to open a chunk ui with all its info (its verts, states), with a
	  close button
- Hotkeys made easy: zox_on_key_pressed(key_z, test_thingo)
- Delete all saves, from the test window
- Click a SoundData to play it
- Profiler: exact frames; the max system time as a red graph over the regular one; plot lines at a set value, scaled
  to the frame's max, several curves (frame time behind, system time in front)
- Terrain depth in the debug options
- A position debugger: a position's curve over time (a Y chart) to steady physics; a character shakes grounded,
  and falls through the ground loading with unstuck off
