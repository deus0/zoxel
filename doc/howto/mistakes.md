# Mistakes to avoid

## An icon given its own pixel size to solve a problem, 2026-12-25

A villager's whole body came out small in its 32 pixel icon, so its texture was made bigger, as large as the body needed.
It fitted, but its pixels were then finer than every other icon's beside it: the art no longer matches.
- Game icons share one size (32), so one pixel is as big on all of them. What's drawn fits the icon, not the other way
- Too small or too much in it: reframe the shot. Crop to what matters (its head and arms, not its feet), pose it, turn it
- The same goes for any one of a set: a different density, scale or outline width for one is a sign to look at its framing

## A test that checks the owner, not what's drawn, 2026-12-25

A pal was made `Invisible` for a few frames while its body was built. The body's mesh takes that tag as it spawns and
nothing takes it off, so the villager came out with no model. Its test passed: it checked the tag on the pal, not its mesh.
- Check what the player sees: the mesh that's drawn, or the picture's pixels
- A tag copied as something spawns has to be cleared on the copy too, or not be used for a moment's hiding

## Rules of play nobody asked for, 2026-12-25
A fix brought a rule of play with it that nobody asked for, and later work read it as the design. An arm that stayed out
when idle was to hang; it was also decided when it's raised, in first person only holding an item, so punch had no fists up
till it swung. It was in the code, a test and the docs as if it was the design, and came as a surprise in play. Asked about
after, it was liked and stays (up on a punch, down a while after). It has happened more than once.
- A fix changes what was asked, what's seen elsewhere stays as it was: look at each skill and view before and after
- How the game plays and looks is its designer's to decide. A choice that had to be made (when, how long, which view) is
  said in plain words with the change, and isn't written in the docs as the design till it's agreed
- Found one in the code or the docs: ask about it, don't build on it
- A test of a made up rule proves nothing, it only guards the mistake

## A byte counting a list that can pass 255, 2026-12-24
`for (byte i = 0; i < length; i++)` never ends once the length is an int over 255: the byte goes from 255 back to 0. A realm's
map colours and the closest point both hung this way.
- Count with an int unless the bound is a small constant (an octree's 8 children) or a byte itself
- A count kept in a byte is the same mistake: 256 things read as none
- To find them, clang-tidy's `bugprone-too-small-loop-variable` over the units `write_split_units` makes (bsh/devops/objects.sh)

## Profile the systems before searching history, 2026-12-20

A terrain load slowed (16s to 61s). I compared old commits and bisected 353 of them, an hour of builds for a step a
time, and a commit only says when, not what. Every piece of work here is a named system, so the profiler says what
at once: time the slow phase's frames (`zox_tst_profile_frame` each frame, `zox_tst_profile_log`, or `--profile` while
playing), sort the systems by their total, then read the top ones' code and count what they walk a frame (a temporary
counter: entities visited, queued, ms). Isolate it to a module test if it needs one. History only once the profile
names a system and its code doesn't explain the change.

Again 2026-12-21: idle fps at far 8 down from 834 to 550 since 11-20, and I bisected 1063 commits first (a marginal
verdict, 697 fps against a 700 cut) and then swept the history, before one profile. The fps fell in steps, so no one
commit owns it. A slowdown between two commits: profile both on the same machine and load first,
`bash bsh/tool.sh profile --bin <old build>` and the current, and compare their systems (doc/howto/profiling.md). A
bisect needs a clean cut, not a noisy fps with a guessed threshold.

## Collections grow, they don't cap, 2026-12-19

Goal 4's persistence collected entities into fixed arrays: 256 waiting for an ID, 16 gear slots on a body, 2 or 4
characters a frame. Each cap was a silent loss: the 257th member waited a frame, a 17th slot was never worn, and
nothing said so. Collect into Core's growable `entity_array_d` (`zox_each_collect`, `get_equip_slots_in_children`
return one, the caller disposes it), or iterate with flecs when nothing moves. A fixed size is only for data that
is fixed (a frame's header, a quaternion), or a documented serialization limit that says so when it's reached.
Grep a diff for `entity [a-z_]*\[[0-9]` before committing.

## Keep long player journeys in the game suite, 2026-12-15

`xr_talk_taskbar` was registered as a regular check even though it starts a game, completes an NPC conversation,
and opens and closes every taskbar tab through simulated controller input. CI killed it at the regular suite's
200-second limit while it was still clicking tabs. Classify tests by the path they exercise. Mark full player
journeys with `zox_tst_set_game` (game tests, `gam/zoxel/tst/xr`, run by `bsh/game_tests/run.sh`, not the XR job's
`bash bsh/tst.sh all --xr-suite`). Keep quick layout, targeting, body and math checks on focused fixtures in their
owning module (the XR body's: `src/xr/tst/body_fixture.c`).

## Follow the codebase's patterns, don't fracture it, 2026-12-13

One review found these in a day's work; each makes a second way of doing something the codebase already does:
- **Raw flecs outside `src/_/flecs`.** `ecs_new_w_pair(.., EcsIsA, ..)` in a module, `ecs_id(..)` in a call: use
  `zox_instance`, `zox_id`. Grep your diff for `ecs_` and `Ecs` before committing.
- **A system that only reacts.** A right click's menu was a normal tag and a main thread system in the spawn phase;
  a one off reaction is a non fragmenting tag and an observer that removes it. Reuse the generic one when it exists
  (`RightClick` and `Clicker`, not `PanMenuPending` and a player link).
- **Function pointer components as hooks.** A view held its menu's function (`PanMenuEvent`): the owner observes a
  tag on its own entity instead (the editor's `NodegraphView` with `RightClick`).
- **Ids indexing arrays.** `block_graphs[vox_type]` with byte `vox_type_*` defines: pass the entity
  (`block_graph_bricks`), a kind is an entity or a tag, not a number.
- **Sentinel values.** A colour's alpha 0 meaning "not set": use a link or a tag for "has one".
- **C tables of picks where entities fit.** Data that names entities (a theme colour per ui part) is entities and
  links, so a change follows by relinking.
- **One game's content in an engine module.** Every block's design (anvil, crate, bed, door: shapes, palettes) was
  written in the models module (`src/models/ins/block_graphs.c`). The line is reuse, not kind: what any game could
  use stays in the engine (graph helpers, node kinds, ui and hud elements, menus every game shares); what one game
  chose to make with it (its blocks, items, looks) is data in that game (`gam/zoxel/`). zoxel's blocks moved to
  gam/zoxel/blocks (doc/patterns/blocks.md); older code doesn't all follow it yet: move a piece when you're in it.
- **Fixed arrays where the ecs holds it.** A model run kept its own values in `values[4]`, a fifth dropped silently,
  beside the nodes module's process variables (`node_variable_write`) that already do it: data the graph decides is
  entities and links, in the module that owns it.
- **Comments the code already says.** A `zox_system_1` in `zoxp_spawn` needs no "main thread because it spawns".

## Node graphs: lessons from texture blueprints, 2026-12-13

- **A graph is shared and immutable.** Never write a graph's variables or nodes from a run: a process writes its own
  (`node_variable_write`, `node_output_write`). `zox_tst_graph_unchanged` saves a graph's text before and after its runs.
- **Never pass a spawning call into `zox_setv`.** It's a macro that uses its entity more than once:
  `zox_setv(node_variable_write(...), ...)` made two variables and the value landed on the wrong one. Store it first.
- **Set a process's variables on `ProcessStart`, not where it's spawned.** In the spawning system its links aren't
  there yet (an observer on a tag added there saw graph 0). `ProcessStart` is added by `node_start_system`, links set.
- **Check a value's type both ways.** An override from a texture of another type than its graph variable, or a pin
  read as the wrong type, silently drew the wrong colour; `node_input_typed` and the override check log an error.
- **A process waits on its entity: delete one, delete the other.** A texture deleted mid run left its process waiting
  on an `End` that never came (`node_graph_linker_removed_event`). One run per entity at a time (another `Generate` waits),
  as `End` doesn't say whose work it was.
- **Don't parent a process to what it draws.** UI code walking an element's children found it (a glyph without its
  index); a link (`NodeProcessLink`) is enough.
- **Per texture values in pixels are pins, not shape data.** A graph's shapes are fractions (one graph, every size);
  a frame's corner and thickness are pixels per texture, so they're node pins wired to process variables.
- **Compare before deleting.** Capture the old generator's output (refs, same seeds and parameters) before removing
  it; the comparison found the plus bars' rounding and the icon circle's odd radius quirk.
- **A tag its reader removes: the reader before its writers.** The removal is deferred. A writer earlier in the same
  merge set a texture's colours and added `Generate`, already on it, then the draw's removal took it off: the old
  colours stayed. The draw runs in zoxp_begin, before the systems that recolour (tst texture_stack_budget, 2026-12-22).
- **Work is a tag per system, not a shared byte.** Writing `Generate`/`GenerateTexture` bytes as `[out]` fields
  (to save a merge from the commands) widened queries: every system walks every entity with the byte and checks its
  value, more query time, more code, and an inherited byte got written through its prefab. Keep the codebase's one way:
  a `GenerateX`/`DrawX` tag added for its system, removed when done (the Draw tags), even at a merge's cost.
- **Latency is the cost.** A node is about two frames; a 7 node frame redraw is ~14 frames. Anything regenerated often
  (hover colours) shows it; plan for flattening, don't hide it with special cases.

## Do not replace Flecs modules with non-Flecs runtime code, 2026-12-10

Core refinement must not create a separate non-Flecs runtime or base-object layer. Runtime behavior belongs in core and
its Flecs modules so ownership, initialization and future runtime module swapping stay consistent. Pure C helpers can have
independent tests, but that test boundary must not become a second runtime architecture. Move code to its natural Flecs
owner when practical and keep the plan consistent with that boundary.

## Do not centralize module behavior in a boss module, 2026-12-09

Turning Imports into a module that called file, shader and GPU functions across the engine recreated an older manager pattern.
That is not the ECS architecture we want. Each module owns its data types, importer systems and reactions. Shared work uses
file/type links, events and explicit pipeline phases; no module keeps a list of other modules' functions to call. Centralized
ordering also hid dependencies and made failures harder to isolate. If a shared resource needs setup, give it explicit ECS
state and let the owning module process its own matching entities. Do not reintroduce a boss module to simplify sequencing.

## Do not move ordinary systems to the main thread to escape ordering bugs, 2026-12-08

Moving update, layout, physics, navigation, or other non-spawn/non-GPU work into `zox_system_1` or a spawn phase as a timing
fix only serializes the symptom away and creates long-term performance and ordering constraints. Keep ordinary work in its
owning threaded phase and fix the event, state, or dependency that reads incomplete data. Main-thread systems are for actual
spawning and GPU work only; deletion alone needs no main-thread move. If a refresh genuinely spawns replacement UI, keep that
spawn work separate from unrelated update logic rather than broadening the main-thread section to make a test pass.

## Test every affected target before committing and pushing, 2026-12-08

`hold_animation` should not have been pushed without first running it in every test context it would enter. The isolated
UI suite exposed that a headless module has no rendered canvas. Before a commit/push, run the new or changed test itself
and every affected module/app/platform suite, then check the resulting CI run. If a test needs app rendering, mark it
app-level rather than leaving it in the headless module suite. A pass in one context never replaces the other checks.

## Naming things after a platform they aren't about, 2026-12-21

`clothes_vr` was the clothes test at Block Res 6, nothing VR in it: bodies a depth finer, which any platform can set.
Its name sent a fix looking for "VR skin", which doesn't exist. Name by what differs (a Block Res, then
a sweep over it: the entry below); a platform name only where the platform itself is what's tested (xr's own module and tests).
Keep platforms out of the engine: its features, settings and tests are the same everywhere, a headset only picks
defaults (the entry below on XR defaults).

## Niche solutions where a general one fits, 2026-12-21

A body's combine was slow on the Quest (65-127ms a body), half of it the clothes' bone resolve: special cases for
clothes (pending lists, covered parts, entries over entries) on a flat grid at one depth. The fixes reached for were
niche too: a cheaper palette lookup (6%), a list of the unset voxels, a frontier flood for that one resolve. The
general solution: the bone octree's weights grown by a cellular automaton through the mask's open spots, one rule for
every part and garment, at any depth. Before optimising a special case, ask what general algorithm it is a case of,
and write that (any depth, any body), not a faster special case.

## A test copied for one setting's value, 2026-12-21

`clothes_res6` and `furniture_place_res5` / `_res6` are copies of a test at one Block Res, added when a bug showed
only there (shorts following the arms at res 6). A copy per value guards one case and hides that the code under it
is depth specific. Unit tests are general and test the engine: depth (any setting) is one variable of the test, its
checks hold at every value (a body's bones the same shape at each depth), never a named copy per value. The fix: one
test swept over the setting (`zox_tst_set_sweep(name, "--block-res", 4, block_depth_limits.y)`: bsh/tst.sh runs it a
process a value).

## A gpu object destroyed while the frame recording uses it, 2026-12-21

Leaving a game crashed the Quest and the desktop on Vulkan: the realm's materials were disposed mid frame, and
`zox_gpu_dispose_program` waited for the submitted frames but destroyed the pipelines the recording frame had bound,
invalidating its command buffer. Buffers and images went through the garbage queue (`vulkan_garbage_add`), programs
didn't. Anything a draw binds goes through it. The tests missed it: end_game_cleanup wasn't in the Vulkan suite,
and the suite's tests run offscreen; a play tester's crash on one backend: run its flow on that backend
(`bash bsh/tst.sh <test> --vulkan --release`, validation in the debug build names the object).

## A system reading another's output through its own query needs a merge between them, 2026-12-21

`chunk_frustum_system` moved into `zoxp_cameras` to cull by this frame's camera (d61fb7999). It reads the camera
planes through a query of its own, which flecs can't see, so nothing made the workers wait: each worker culled while
the camera's worker still wrote the planes, a frame's view a box at the camera, and the chunks beside it (the house the
player stood in) hidden for a frame. Game breaking on the Quest and PC, and no test saw it: the flyby moved, and
`camera_frustum` is pure maths. Before moving a system to a phase, check who writes what it reads: a reader through
its own query (a filter, `zox_system_ctx`) needs a merge after its writer (`pipeline_syncs` lists the merges, its
`zox_tst_pipeline_ordered` pairs check them; `cull_frame` sees this one on bare chunks). Stand still too: `tst play_still` fails on any chunk beside the camera
that stops drawing.

## Run lint_builds before every push, 2026-12-21

`make run` broke twice in a day and nothing caught it: the profile's own systems used the `--timings` macros before
their components were declared (only `make run` builds with `--timings`), and moving the scripts renamed a path inside
a flecs patch's comment, so it no longer matched any `flecs.c` already patched. The test run skips `lint_builds`, so
run it by hand before a push: `bash bsh/tst.sh lint_builds`. It checks `make run`'s flags (`--logs --timings`) and
the flecs patches as well as each platform. A path rename never edits a patch's text: patches match code already applied.

## Reproduce the reported path before fixing or minimizing it, 2026-12-08

A hand-spawned NPC passing `npc_leash` was treated as evidence that naturally spawned NPCs no longer got stuck, but the
live issue remained. A helper test or a substitute spawn path proves only the path it exercises. First reproduce the
reported behavior through the real game flow and record the abnormal state; then identify the root cause, fix it, and
reduce that observed failure into a focused regression test. Never claim a fix merely because a different path passes,
and do not minimize away the conditions needed for the first reproduction.

## Do not move generic relationships into a consumer module, 2026-12-07

`CharacterLink` was moved from Characters to Players to break a Vrays dependency cycle. That would have been a serious
ownership regression: the link can connect any entity to a character, including cameras, quests and other non-players.
A relationship belongs with the entity type it references, not with whichever consumer makes an isolation check easier.
Restore the generic relationship to its owner and remove the unwanted consumer dependency instead; Vrays debug helpers
now accept the entity carrying `RaycastVoxelData` directly, leaving higher layers to resolve their own character links.

## Do not turn a small extraction into tooling machinery, 2026-12-07

The strings extraction initially added a discovery wrapper, a nonstandard `interface.c`, extra name/reflection moves and
module aliases just to satisfy isolated-test tooling. That fractured ownership and introduced cycles instead of solving
the requested move. Keep a submodule to its existing conventions: local implementation and tests, the owning module's
normal registration, and existing public interfaces. Do not add wrappers, new file kinds, dependencies or architectural
migrations for a small extraction. Use the project's zox wrappers rather than direct Flecs calls. If tooling cannot
represent a valid submodule, raise the limitation instead of contorting the code around it.

## Do not add ad hoc headers during another module's refactor, 2026-12-06

After the visibility repair, an unrelated PNG call blocked the build while its owning module was being extracted. Adding
a new header for that function would fracture the module interface and duplicate work already in progress. Leave the
other task's implementation intact and report the blocker, or use the interface mechanism it already owns. Do not add
headers, extern declarations, or dependencies merely to make a locally convenient build pass.

## Do not edit the temporary module manifest to hide an ownership error, 2026-12-06

When moving PNG output out of core left `graphics/fun/screenshot.c` calling a later `saves` function, adding
`graphics _ saves` to the old `module_dependencies.txt` only authorized the bad reference. It did not repair the ownership
boundary, and manually changing include order would have the same problem. This hand-maintained manifest has since been
removed; dependencies are inferred from source and reported in `doc/stats/dependencies.md`. Move the
implementation to the layer that owns the behavior, or redesign the call through an existing lower-layer interface.

## Moving code down cannot add dependencies upward, 2026-12-06

Moving follow, trail and billboard code under transforms initially added camera, rendering, geometry and timing references
that the lower module could not declare. Manual externs and string-based lookups only hid the boundary violation. Shared
pose code must use data owned by its own layer or below it: core timing/pipeline interfaces, generic visibility, motion
links, and a viewpoint tag supplied by the camera-owning module. Do not reference `Camera3`, rendering components or
higher debug helpers from transforms. Run the isolated module build before committing the move, not only the unity game.

## Do not replace 3D spatial navigation with child order, 2026-12-06

A 2D pointer-space navigator skipped 3D-only elements and broke the XR menu. Restoring ordered stepping for 3D was a bandage: it hid the missing spatial path and also intercepted horizontal slider input. Splitting 2D and 3D into separate navigation policies fractures the codebase and makes both harder to maintain. Keep one candidate search and selection rule; only coordinate extraction may differ. Both UI dimensions already share `LayoutPosition`; accumulate it with parent layouts, anchors and scroll offsets to obtain canvas-relative centres. Preserve the owning systems' input responsibilities rather than making a fallback consume slider directions. Test a real 3D menu and slider alongside the minimal 2D layout.

## Restored GPU buffers are not ready to draw, 2026-12-05

A valid GPU link is not proof that its resource is initialized. Android intermittently crashed in `glDrawElements` after restoration, while lifecycle tracing showed the same render texture later initialize correctly and draw. Dirty-skip guards only hid the ordering problem and broke ordinary canvas buttons. Two guards nevertheless survived the first cleanup in `basic3_render_system` and `render_uis`; they could hide pending status-bar updates and were removed without restoring the workaround.

The reproduced root gap was restoration enabling draws after allocating buffers but before uploading their data. The fix is upload-published `MeshRenderCount`: elements start at zero, disposal resets them to zero, and the basic3 and 2D uploaders set their index count only after writing the buffers. Renderers respect zero without consulting `MeshDirty`; ordinary edits retain the old count while their update uploads. The local hardware Android emulator reproduced the null-pointer crash and then passed both smokes and minimize/restore with the same process id. Trace the complete render-texture lifecycle and preserve the existing initialization pipeline rather than adding speculative draw guards. Keep the desktop `gpu_restore` and `gpu_restore_game` image/count antitheses alongside the Android lifecycle test. A restore step marks only what its own module owns, never relying on another module's observer to undo it (2026-12-19: rendering3 re-marked gpu skeletons after chunks3 cleared them, the arm never drew again); a restore test compares the same meshes before and after, not a count.

## Android paths need core pathing and terminated strings, 2026-12-05

Test captures initially used the desktop-relative `../../tst`, then an unterminated Android `data_path` produced garbage in the path. Platform tests must use the core pathing layer's writable data directory, not a hardcoded desktop path or a direct platform API in the test. Android pathing now uses `zox_copy_string`, which includes the null terminator; `clone_str` does not.

## Chunk-local positions depend on depth, 2026-12-05

Lowering `terrain_depth` without moving fixture coordinates is not a valid optimization. A chunk's side is `1 << depth`, so a floor at `y = 4` belongs to layer 0 at depth 3, not to the layer-1-only fixture. The first depth-3 floor test therefore queued its floor into nonexistent chunks and drew nothing. Moving it to `y = 12` reached the chunks, but the two-depths-coarser floor then measured much darker than full detail, so it was not the same lighting fixture. Recompute chunk and local coordinates for the new depth, and keep the original depth when exact LOD sampling is part of the assertion. Use a lower depth only after proving the smaller fixture preserves the regression checks and antithesis.

## Tests belong beside the owning module, 2026-12-06

A generic navigator auto-selection test was initially placed under dialogues because that was where the symptom appeared. That couples a lower-layer unit test to a higher feature and leaves the owning module without its own regression coverage. Put the minimal test beside the behavior it checks: a generic window and navigator under `ui/navigation`, using the existing `NavigationElement` tag and only lower-layer fixtures. Keep real input and feature integration in a game test such as `npc_talk`; neither layer replaces the other. Apply this placement rule to future tests rather than adding to the collection of higher-module tests awaiting refactoring.

## Test counters must identify their subject, 2026-12-04

`punch_wind_up` counted every melee hit in the world, so an NPC fighting nearby could fail the player's single-hit check. Count hits through the character's `PlayerLink`, not a global total alone. Timing assertions must also use the scenario's units: the hit is allowed two frames, so `2 * zox_delta_time` is meaningful at CI frame rates while a fixed 0.1 seconds is not.

## Cleanup must stay centralized, 2026-12-04

While investigating a healed block's missing mesh, an explicit mesh invalidation was added to `remove_block_health`. That contradicts the cleanup design: callers should only destroy the entity, while the `VoxelDrawn` removal observer handles remeshing. Do not patch individual callers with knowledge of rendering cleanup. Fix the observer, its parent lookup, or its scheduling so a plain destroy works for every path.

## Concurrent test builds replace the shared binary, 2026-12-04

Running a focused build while `bsh/tst.sh all` was still running replaced the binary used by later tests in the full suite. Those tests failed with `nice: './zoxel-dev.bin': No such file or directory`, so the run was invalid and had to be restarted. The process mistake was running concurrent tests without separate output targets; the build defect should have been raised with the architect immediately rather than worked around silently. Use `zox_tst_dir=<name>` for independent logs and binaries, and stage final builds to a temporary file in the target directory followed by an atomic rename rather than deleting the target folder.

## Mixed-LOD chunk borders, 2026-12-01

A reduced octree parent can hold a solid voxel value while one or more of its children on the touching face are air. Both terrain meshers used that parent to cull a coarse face beside a finer chunk. A single fine air cell in a 2×2 patch then produced zero vertices where a quad covering one quarter of the coarse face was needed. Emitting the whole coarse quad covers the other three cells with internal geometry.

The chunk tests repeated the mesher's assumption. One expected zero faces, and the stream audit sampled the finer neighbour at the coarse mesh's depth. This let missing geometry pass. Derive expected visibility from each neighbour's drawn depth and material, then compare it to the positions and directions of the emitted faces. Check missing and excess coverage separately. A passing stale-parent test with a uniformly solid touching layer exercises a different case.

Reproduce with the following commands from the repository root.

```sh
bash bsh/tst.sh chunk_sides
bash bsh/tst.sh chunk_lod_faces --nobuild
bash bsh/tst.sh gpu_lod_borders --nobuild
bash bsh/tst.sh stream_seams --nobuild --cpu_meshing
bash bsh/tst.sh stream_seams --nobuild --gpu_meshing
```

The corrected chunk fixture exposed omissions in all six directions. In the OpenGL software-rendered streaming fixture, 1,726 fine border-cell observations lacked coverage across 573 settled border comparisons. The count accumulates across stages and can include the same location more than once.

## Terrain playtest startup

The terrain camera playtest was registered with the menu-only flag and waited for a character that could never spawn. Use normal game startup for this scenario. Inspect fresh surface, roaming and underside captures and use the same world seed when comparing meshers. A saved screenshot alone only establishes that a frame was captured.

## Event state isn't dead because nothing reads it today, 2026-12-13

To speed up texture graphs, `Dirty` was dropped from node processes (and `PreInitialize`) because no observer read
them. That was wrong: an entity's events (`Dirty`, `Begin`, `End`, `Initialize`) are the design that lets any module
react by observer without knowing or planning around the phases they happen in. Removing them for a few percent
loses that phase independence: modules depend on phase order again, and the next module to need them has to add them back. Keep event state;
when something's slow, cut work elsewhere, and stop once its speed is acceptable (plans/nodes2.md, branch nodes2).

## A platform call from a feature module, a hook, then over engineering, 2026-12-16

The About tab's Discord button needed to open a link. Three tries before the plain one:
- `SDL_OpenURL` called from huds behind `#ifdef zox_sdl`: a feature module tied to one platform (isolation builds,
  headless and other backends break or silently lose it)
- a hook, a function pointer in apps that sdl's import filled in: the same coupling hidden, NULL until an import
  runs, depending on include order (it didn't build), and nothing to see
- a component on the app (`AppOpenUrl`) with an sdl observer: it worked, but it was over engineered: a component,
  an observer and finding the app, for a one off call with no state to keep

The plain fix: the click event's callback calls `zox_app_open_url(url)`, an apps function each platform defines
(sdl opens it, headless and glut do nothing), as `zox_set_app_fullscreen` is. Use what the codebase already does for
the same kind of thing before inventing a mechanism; a component and observer are for state, not one off calls.

## XR changing game logic, not setting defaults, 2026-12-18

XR's startup set `character_spawn_rate_max = 2` beside its graphics defaults, halving the npcs every chunk spawns on a
headset. On the Quest no villagers were met in town, none on the map, and it read as a spawning bug. A platform's code
sets its settings' defaults (graphics, lod, comfort) where the player can see and change them, nothing else; it
never changes how a game system behaves. The world's content is the same on every platform; if a headset can't keep
up, that's a setting the player picks (Npc Spawn), or a performance fix, not a quiet platform override.

## A test waiting on a component that means something else now, 2026-12-21

block_vox_hits waited for a bed's MeshVertices as its "meshed" signal. Once vox lods filled off the frame
(model_grids goal 2) MeshVertices was set at fill, a frame or more before the mesh existed, so the rays were cast at
frame 1 instead of frame 296 and hit a slime still standing on the bed. Wait on the state the check needs (a drawn
mesh: MeshRenderCount) not on one that used to arrive at the same time. A fixture that places things also keeps the
game's spawns out of its chunk (CharactersSpawned) so nothing else stands in the way.

## A todo audited by whether its names still exist, 2026-12-21
refactors.md was checked by grepping each item's component and system names: a name found meant the item was open.
DeactivateDelay was still declared but its only system was commented out and nothing set it, and BlocksDirty was
already a tag, so both looked open when they were done. An item is open only when its live code (not comments, not a
lone declaration) still does what the item wants changed: read the uses before calling it open or sizing it.
