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

- Inventory baseline (2026-12-10): 693 registered tests: 299 headless module tests, 394 app-marked tests including 79
  full-game scenarios. That leaves 315 non-game app/integration registrations as the upper bound for migration residue;
  app-marked does not necessarily mean game-hosted, since isolated render fixtures such as `hold_animation` retain the marker
- Module app fixtures: reuse the isolated UI app/canvas fixture where it supplies the actual prerequisites.
  `particle_glow` still needs its menu camera and HDR capture path. `npc_attack_void` still needs projectile spawning separated from shader/UI resources.
  `parts_tabs` needs its populated parts canvas, while `lines_render` and `lines2_render` need their game/UI cameras.
  `network_pair` and its client stay in the separate two-process game suite. Keep these explicitly game-hosted while their
  companion pure tests run in the module suite; the detailed follow-up list is
  in [howto/tests.md](../howto/tests.md#module-isolation-follow-ups)
- Further module fixtures: `model_views`, `instance_views`, `gpu_mesh_views`, `slime_view`, `model_shapes`, `vox_import`
  and `colored_parent_shell`
  need their direct asset/camera setup isolated from the menu host. GPU light/neighbour/stress tests need a compute context
  without a game. `water_light`, `chunk_uvs`, `block_sides` and `glow_view` need direct visual-chunk fixtures.
  These stay app-hosted
  until those fixtures exist. Dialogues is the first rendered module opt-in, so its `dialogue_resize` app registration is
  discovered automatically. `hold_animation` remains an isolated proof, not a UI opt-in; restore a whole module only after
  its isolated app suite passes without changing assertions. `home_ground`, `home_ground_view`,
  `sea_level`, `sea_faces` and `lakes` still need their generated-realm/camera fixtures or separate game flow.
  `glow_light` and `lamp_light` were labelled headless but still wait on visual-mesh completion; give them direct mesh
  fixtures before restoring their module registrations
  Editor's 18 UI scenarios currently form one app-hosted integration suite and need a module-owned editor fixture.
  `icon_bake`, `gpu_mesh`, `gpu_mesh_grow`, `gpu_mesh_uvs`, `gpu_mesh_materials` and `gpu_vox_colors` likewise need direct
  render/compute fixtures; their 11 other Chunks module tests already pass independently
