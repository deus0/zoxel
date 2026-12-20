# Settings and launch arguments

In this fictional `rlyeh` module, the **R'lyeh Shimmer** slider in Options → Video controls how much the drowned city's
obelisks shimmer while Cthulhu dreams. It ranges from `0` (off) to `1` (full strength), with a default of `0.5`.
The same value can be set at launch with `--rlyeh-shimmer 0.25`.

## Spawn the setting

Declare `zox_tag(SettingRlyehShimmer)` in the owning module's `com/_.c` and register it with
`zoxd_tag(SettingRlyehShimmer)`. The tag identifies the setting in ECS. Its display name is also its save-file key,
so keep that name stable.

```c
// Module state, declared before the settings and argument handlers.
static const char rlyeh_shimmer_name[] = "R'lyeh Shimmer";
static const float2 rlyeh_shimmer_bounds = { 0, 1 };
static float rlyeh_shimmer = 0.5f;

void rlyeh_settings(ecs* world, entity app) {
    const entity setting = spawn_setting_float(
        world, app, rlyeh_shimmer_name, rlyeh_shimmer, rlyeh_shimmer_bounds);
    setting_tags(world, setting, zox_id(SettingTabVideo), zox_id(SettingRlyehShimmer));
}
```

Call the spawn function once from the owning module's app initialization path. An existing `apps.App` +
`core.Initialize` observer can call it for each app it receives. The tab tag places the control in Options, and
[Saves](../../src/saves/settings/sys/_.c) handles persistence. Use `spawn_setting_byte_slider` for an integer slider such as
**Dream Depth** (1–8), or `spawn_setting_byte` for an on/off control such as **Elder Sigil**.

## Apply changes through Dirty

The slider and config loader write the value, add `Dirty` for the live reaction and add `Refresh` for the save
pass. Core's cleanup observer removes `Dirty`, so dragging the slider can trigger it again. Other code can use
`set_app_setting_float` and its byte or int variants to perform both steps.

```c
// src/rlyeh/eve/_.c
static void rlyeh_shimmer_on_dirty(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        rlyeh_shimmer = zox_getv(it->entities[i], SettingFloat);
        zox_each_begin(RlyehObelisk);
            zox_setv(e, ShimmerStrength, rlyeh_shimmer);
        zox_each_end();
    }
}

// In the module's event registration.
zox_on_add(rlyeh_shimmer_on_dirty, [none] settings.Setting,
    [none] rlyeh.SettingRlyehShimmer, [none] core.Dirty);
```

Give the obelisk prefab a `ShimmerStrength` float component and initialize it from `rlyeh_shimmer` when spawning
an instance. The observer updates existing obelisks. Their existing GPU upload system reads `ShimmerStrength`
in `zoxp_gpu_upload` and supplies the shader uniform alongside its other material values. For a setting that only
controls a module-wide value, the observer can stop after assigning that value.

## Terminal and launch arguments

[Spawning a setting](../../src/settings/ins/setting.c) creates an app argument for the debug terminal.
The name is lowercased with spaces converted to hyphens. For **Dream Depth**, use `/set dream-depth 3`.
A toggle also accepts `/toggle elder-sigil`. [The terminal handler](../../src/settings/eve/arg.c) checks
the value and triggers both tags. A command-line flag needs its own early registration.

### Add the launch argument

Register the flag under the owning module and observe `ArgInvoke`. Launch arguments run before app settings are
spawned, so the handler sets the initial module value. Reuse the slider's bounds for numeric validation.

```c
static void rlyeh_launch_arg(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (!launch_argument(world, it->entities[i], zox_lookup(world, "rlyeh"), argv)) {
            continue;
        }
        if (strcmp(argv[1], "--rlyeh-shimmer") == 0) {
            double value;
            if (!parse_arg_number(argv[2], &value)
                || value < rlyeh_shimmer_bounds.x || value > rlyeh_shimmer_bounds.y) {
                zox_logw("--rlyeh-shimmer expects one finite number between 0 and 1");
                continue;
            }
            rlyeh_shimmer = (float) value;
            zox_settings_set_by_args(rlyeh_shimmer_name);
        }
    }
}

// In import_rlyeh, after zox_module(rlyeh).
static const char* launch_args[] = { "--rlyeh-shimmer" };
spawn_launch_args(world, zox_lookup(world, "rlyeh"), launch_args,
    sizeof(launch_args) / sizeof(*launch_args));
zox_on_add(rlyeh_launch_arg, [none] args.ArgInvoke);
zox_launch_help("Game",
    "        --rlyeh-shimmer <n>  the R'lyeh Shimmer setting, 0 to 1\n");
```

Mark the exact setting name with `zox_settings_set_by_args` after accepting the value. The config loader skips
that key so the slider starts at the launch value. An invalid argument leaves the default and config load behavior
in place. The slider can still be changed and saved during play. A later save writes all current settings, including
any launch values still in effect. For a toggle, register both flags if both states
need a launch override, such as `--elder-sigil` and `--no-elder-sigil`.

Add the real flag to [Commands](../engine/commands.md). Check the default, both endpoints during a live drag,
and a saved value that differs from the launch value. Try a missing or out-of-range argument with the same config
to check that the saved value still applies. For an entity-driven visual setting, check an existing instance and
one spawned after the change.

See [launch_args](../../src/_/tst/launch_args.c) and [settings_args](../../src/settings/tst/_.c) for the
two input paths. The engine's Fog slider and `--fog` flag use this settings and launch flow. See the
[setting and observer](../../src/rendering/sys/settings.c), [argument handler](../../src/rendering/fun/terminal.c),
[launch registration](../../src/rendering/_.c), and [settings reference](../modules/settings.md).
