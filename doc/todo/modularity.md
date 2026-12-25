# Modularity refactors
Making the codebase more modular now

- core polish
    - move platforms out into its own module

- update the header generator to have no hard paths, it needs to go through each module under src and make a header file
    - remove hardcoded lists
    - build every module into a .o file
    - make sure the devops builds are using them
    - finish the tests polish first

### Module split (engine refactor)

The [modularity plan](../plans/modularity.md) covers build baselines, the Flecs macro changes and the later module-by-module rollout.
1. Audit `src/_/flecs` separately from the Core object split: align folder and file names with the project's existing module
   conventions, review non-standard groupings such as `comm`, and reduce the macro surface where that removes handling rather
   than hiding behaviour. No new `entity_*` naming layer
2. Remove `extern` completely: existing uses were temporary while ordering and module ownership were unfinished. Remove
   call-site ordering workarounds first, then replace shared-global linkage through proper module ownership, ECS data and
   explicit module APIs. Do not hide `extern` inside another macro and count that as removal

### Module tests

- Done (2026-12-12): every module audited ([module_tests.md](../plans/module_tests.md), all rows done); 14 modules run
  their app tests in their own builds (bsh/tst.sh `verified_modules`: dialogues sounds apps rendering textures geometry
  chunks particles lights models ui editor terrains huds), the rest headless there and app tests in the full app. The
  fixtures and their list: [engine/tests.md](../engine/tests.md#patterns) (Fixtures by module)
- Left in the full app until they have a fixture of what they use (each marked `zox_tst_set_full`):
  - `lines2_render`: its ui line needs a canvas (ui, above geometry)
  - `icon_bake`: a realm's item models (models, above chunks), wants a one-model fixture (queued: icon-bake-fixture)
  - terrains' streamed land tests (tables_stream, two_streamers, coop_streamers, stream_unload, lod_flyby,
    lighting_disabled, perf_terrain): nothing generates land in terrains' build (heights is above)
  - glow_views, lamp_views (the menu camera's post pass, the lamp model), terrain_render (the test level)
  - huds' exit_game, split_screen (a played game)
- Not opted in yet (their app tests run in the full app): npcs (`npc_attack_void`: projectiles apart from shader and ui
  resources), parts (`parts_tabs`: its populated parts canvas), towns (`home_ground`, `sea_level`, `lakes` and the
  rest need a generated realm fixture)
- Game tests, by design: the two process `network_pair` and its client; `model_shapes` (gam/zoxel/characters/tst/models) moves
  back as an engine test of general model shapes once it doesn't rely on zoxel's content ([current.md](current.md))
