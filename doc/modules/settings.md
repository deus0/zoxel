# Settings

Each app setting is a child of the app with `Setting`, `ZoxName` and one value (`SettingByte`, `SettingInt`
or `SettingFloat`). The label also supplies the file key and the basis of its terminal argument.
[Settings components](../../src/settings/com/_.c) describe three roles.

- `SettingToggle`, `SettingByteSlider` and `SettingFloatSlider` select the control. Slider bounds live on the entity.
- Tab tags place controls in Video, Sound, Inputs, World or Game. Debug settings are available through the terminal.
- An owner tag such as `SettingFog` identifies the setting for observers.

## A module's settings

Follow [the setting and argument pattern](../patterns/settings.md) for a complete example. The owning
module registers its setting once on the app and applies changes through an observer. [Rendering](../../src/rendering/sys/settings.c)
observes `apps.App` with `core.Initialize`. [App boot](../../src/apps/eve/boot.c) still calls the
Saves and Sounds builders directly. Use one registration path per setting.

Each spawn helper also creates the app's [terminal command](../engine/args.md#setting-commands).
A launch override arrives earlier, before the app exists. Validate it and record the exact setting
name using `zox_settings_set_by_args` so the config reader skips that key.

The [Options menu](../../src/huds/ins/settings.c) lists sliders before toggles and sorts by name within
each group. `SettingGroupLink` nests dependent settings under a controlling toggle. Mark an unavailable
control with `SettingUnsupported`. [Post processing](../../src/rendering/cameras/post_processing/eve/_.c)
shows both patterns and checks capability at runtime.

## Changing one

The [typed setters](../../src/saves/settings/sys/load.c), [Options menu](../../src/huds/ins/settings.c)
and [terminal](../../src/settings/eve/arg.c) write the value before adding two tags.

- `Dirty` triggers the owner's live reaction. Core removes it after observers run.
- `Refresh` schedules `Update` for the save system. Repeated refreshes can keep `Update` present,
  so observing its addition would miss later slider values. See [core update logic](../../src/_/sys/update.c).

### In a world already there

A setting shows in the world as it's changed, nothing to restart:

- Near RD, Far RD and No Lods stream again round each player, standing still or not (`streaming_restream`).
- Lighting lights every chunk again when it's turned on (`chunks_relight`), and builds the land's meshes again either way.
  Ambient Occlusion and Greedy Meshing build models' meshes again (`voxel_meshes_refresh`).
- These wait: GPU Meshing (a chunk mesh takes it as it spawns), Block Res (blocks made after) and Vertical RD (land made after,
  [bugs.md](../todo/bugs.md)).

## Save and load

- **Save:** `setting_save_system` runs on settings with `Update` (after `Refresh`), and writes them
  all once. [Save pathing](../../src/saves/pathing/fun/save_dir.c) uses `$XDG_CONFIG_HOME/<game>/settings.cfg` or
  `~/.config/<game>/settings.cfg` on Linux, the app's config folder on Windows, and the shared app saves location on Android and Web. `--nosaves` uses
  the test's temporary saves root. Lines are `name:type:value`, i.e. `Music:float:0.5`; floats keep round-trip precision.
- **Load:** the app's `LoadSettings` goes start, spawn, run, end; at run it reads the file and sets each by name.
  The reader skips incomplete lines and keys set by launch arguments (`--tiny` sets Far RD).
  Successfully applied entries schedule a save of all current values.

### No Saves and test isolation

`No Saves` is a debug byte setting owned by Saves. It does not delete or disable persistence: it redirects saves to a
per-process temporary folder, so tests can still verify saving and loading without touching real data. `--nosaves` enables
it before settings load and calls `zox_settings_set_by_args("No Saves")`, so a copied settings file cannot turn it off and
redirect a test to the real folder. Toggling it off explicitly restores normal platform save paths; enabling it again makes
a temporary root when none is set. The test runner already passes `--nosaves` by default.

## Tests

| Test | Checks |
|---|---|
| settings_spawn | every module's settings on the app, each once |
| settings_apply | one setting of each module reaches its global, and the file |
| settings_drag | one changed every frame reaches the game every frame |
| settings_load | a file loaded sets the game's values, bad lines skipped |
| settings_persist | integration/game test: a file loads at boot, changed values save exactly, then reload; the old one-decimal writer fails it |
| settings_live | Lighting off and on in a world: its meshes unlit, then lit as before; AO and greedy meshing build models again |
| render_distance | Far RD and Near RD change what a still streamer has loaded, and its detail |
| pause_settings | Settings on the pause menu, below Resume and above Leave, opens the options and comes back |
| settings_restart | two app processes: the first saves known values and exits, the second verifies boot loading and exits; passes native and Android |
| options_toggle, xr_options | the menus that change them |
| options_tabs | the menu's tabs: visible settings appear on their intended tabs in order |

See [settings coverage](../../src/npcs/tst/settings.c), [application checks](../../src/npcs/tst/settings_apply.c)
and [terminal argument tests](../../src/settings/tst/_.c).
