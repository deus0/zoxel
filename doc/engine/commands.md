# Commands

Command line flags for the game binary. Pass any number of them, in any order:

```bash
./bin/zoxel_linux_arm_opengl_sdl_dev/zoxel-dev.bin --autostart --tiny --windowed
```

The binary lives in `bin/zoxel_<os>_<arch>_..._dev/` (debug) or the matching release folder,
see [Onboarding](../howto/onboarding.md#2-build-and-run). Run it from its own folder, which is what
`make rund` and `bsh/tst.sh` do.

Each module parses its own flags, with a `process_arguments_*` function registered by
`add_hook_terminal_command`. To add one, find the module's `fun/terminal.c` (or `arguments.c`)
and add it to this doc and to `--help` too.

`-h` / `--help` prints a short version of this list and exits. Its text is in
[help.c](../../src/_/args/help.c), keep it in sync when adding a flag.

## Window and Display

| Flag | Effect | Source |
|---|---|---|
| `-w` `--windowed` | windowed mode | [apps](../../src/apps/fun/arguments.c) |
| `-f` `--fullscreen` | fullscreen, overrides the saved setting | apps |
| `-g` `--halfscreen` | half screen sized window | apps |
| `-s` `--splitscreen` | split screen local coop | apps |
| `--nodecor` | no window decorations | apps |
| `--window WxH` | a window this size, windowed (tests that draw little: `zox_tst_set_args`, [tests.md](../howto/tests.md) Render tests) | [apps](../../src/apps/_.c) |
| `--background` | hidden window, no sound, no mouse lock or focus pause (tests use it) | apps |
| `-z` `--headless` | no window | apps |
| `--vsync` `--enablevsync` | vsync on | apps |
| `--novsync` `--disablevsync` | vsync off | apps |
| `-tu` `--tinyui` | UI scale 1 | [ui](../../src/ui/fun/arguments.c) |
| `-su` `--smallui` | UI scale 2 | ui |

## Graphics

| Flag | Effect | Source |
|---|---|---|
| `--gles` | use OpenGL ES straight away, skipping the desktop GL check | apps |
| `--es` `--opengles` | use OpenGL ES | [sdl](../../src/apps/sdl/set/terminal.c) |
| `--openglcore` | use desktop OpenGL core | sdl |
| `-e` | OpenGL ES override for the renderer | [rendering](../../src/rendering/fun/terminal.c) |
| `--nopost` | start with Post Processing off: screen cameras draw direct, with no screen render texture; the Video toggle can enable it live, and the flag overrides the settings file | [rendering](../../src/rendering/fun/terminal.c) |
| `--noskybox` | no skybox, leaving a plain camera background for tests | apps |
| `--nohud` `--noui` | no UI, for screenshots of the world | apps |
| `--outlines` / `--nooutlines` | the Camera Outlines setting (outlined vox models, doc/features/outlines.md), over the settings file's | [post_processing](../../src/rendering/cameras/post_processing/fun/terminal.c) |
| `--tonemap <n>` | the Tonemap setting: how a render camera's colours past 1 reach the screen, 0 clamp, 1 soft, 2 filmic (doc/plans/hdr.md), over the settings file's | [post_processing](../../src/rendering/cameras/post_processing/fun/terminal.c) |
| `--bloom` / `--nobloom` | the Bloom setting: bright colours glow into their surroundings (doc/plans/hdr.md), over the settings file's | [post_processing](../../src/rendering/cameras/post_processing/fun/terminal.c) |
| `--hdr` / `--nohdr` | the HDR setting: the screen itself in hdr (hdr10 or scrgb), vulkan only, doc/plans/hdr.md B | [post_processing](../../src/rendering/cameras/post_processing/fun/terminal.c) |
| `--hdr-canvas` | hdr output's canvas and encode over an 8 bit swapchain, passed through (a test, looks as off) | [post_processing](../../src/rendering/cameras/post_processing/fun/terminal.c) |
| `--portal-scale <n>` `--portal-distance <n>` `--portal-rate <n>` `--portal-views <n>` `--portal-depth <n>` `--portal-far <n>` | [portals](../modules/portals.md)' views: their resolution to the screen's (0.1 to 1), the metres they show from (0 never), frames to a picture, how many a camera has at once, how many portals deep, and the chunks streamed round a way out | [portals](../../src/portals/fun/args.c) |
| `--fog <n>` | the Fog setting (0 to 1, as in the menu), over the settings file's | [rendering](../../src/rendering/fun/terminal.c) |
| `--bones` | the bones debug view: bone gizmos (joint lines, boxes turned with their bones, in their paint) over the skeleton meshes see through and painted by bone, as the Gizmos debug ui's Bones (i.e. `bash bsh/tools/punch.sh --bones`) | [bones](../../src/bones/fun/debug.c) |
| `--verbose` | detail logs (`zox_logv`): paths, settings, gl version and renderer, splashes; the default log keeps to warnings, errors and few lines | all |

On boards without desktop GL (i.e. the Mali boards), the game falls back to ES by itself.

## Game

| Flag | Effect | Source |
|---|---|---|
| `--autostart` | skips the menus, starts a new game | [huds](../../src/huds/fun/terminal.c) |
| `--continue` | skips the menus, continues the newest save, a new game if none (headset: `debug.zoxel.autostart continue`, `new` for `--autostart`) | [huds](../../src/huds/_.c) |
| `--tiny` | terrain stream distance 3, height 3 | [terrain](../../src/terrains/voxel/fun/terminal.c) |
| `--medium` | terrain stream distance 6, height 3 | terrain |
| `--large` | terrain stream distance 12, height 4 | terrain |
| `--gpu_meshing` | solid and liquid chunk meshes meshed by a compute shader (cpu meshing without compute), [plans/gpu_meshing.md](../features/gpu_meshing.md); vulkan's default | terrain |
| `--cpu_meshing` | chunk meshes built on the cpu; opengl's default | terrain |
| `--vox_gpu_meshing` | vox models' lod and skeleton meshes meshed, coloured and skinned by a compute shader, [chunks3.md](../modules/chunks3.md); vulkan's default | terrain |
| `--vox_cpu_meshing` | vox models meshed on the cpu; opengl's default | terrain |
| `--greedy_meshing` / `--no_greedy_meshing` | vox models' faces merged where they draw the same (on by default), the Video setting "Greedy Meshing", [chunks3.md](../modules/chunks3.md) | terrain |
| `--near <n>` | terrain high-detail radius (1–8, capped by far distance); smaller values reduce near octree and meshing work | terrain |
| `--far <n>` | terrain stream distance n (height as set) | terrain |
| `--vertical <n>` | terrain stream height n: the land scales with it (n / 4: taller, hills and lakes wider, the sea with them), heights are bytes (255 at most) | terrain |
| `--freeroam` | free camera, not attached to the player character | [games](../../src/games/dat/rules.c) |
| `--nonpc` `--nonpcs` | no npcs spawn | [characters](../../src/characters/set/_.c) |
| `--noblockvoxes` `--nominivoxes` | no block voxes (minivoxes) | [models](../../src/models/fun/_.c) |
| `--nosaves` | saves go to a temporary folder (`/tmp/zoxel_nosaves_<pid>`), real saves untouched | [saves](../../src/saves/fun/terminal.c) |

The terrain sizes override `Far RD` from your settings for that run.

## Audio

| Flag | Effect | Source |
|---|---|---|
| `--nosound` `--nosounds` | no sound effects | [sounds](../../src/sounds/fun/terminal.c) |
| `--nomusic` | no music | [musics](../../src/musics/fun/_.c) |
| `--sounds` | sounds on again after `--background`, i.e. to listen to a test | [apps](../../src/apps/fun/arguments.c) |

To record what the game plays: `SDL_AUDIO_DRIVER=disk`, the mix goes to `sdlaudio.raw` beside the binary
(stereo float32, 44100hz). See [audio.md](../modules/audio.md).

## Engine

| Flag | Effect | Source |
|---|---|---|
| `--fps <n>` | target frame rate | [_](../../src/_/_.c) |
| `--singlethread` | runs systems on one thread, useful when hunting races | _ |
| `-p` `--profiler` | enables the flecs profiler (also `make profiler`) | _ |

## Networking

| Flag | Effect | Source |
|---|---|---|
| `-x` `--server` | server mode | [networking](../../src/networking/fun/_.c) |
| `--client` | client mode | networking |
| `--online` / `--offline` | networking on / off | networking |
| `--lan` | connect to the local ip | networking |
| `--net-port <n>` | the first host port (hosts take the first free of it and the 7 after, clients ask them all), 12346 | networking |
| `--net-lose <n>` | drops a share of all sent packets, 0 to 90 percent (off by default) | networking |
| `--fake-packets` | the old test sender: random packets every 3 seconds to each connection (off by default) | networking |

## Tests and Debugging

Usually run through `bash bsh/tst.sh`, see [Onboarding](../howto/onboarding.md#7-tests).

| Flag | Effect | Source |
|---|---|---|
| `--profile` | logs every frame over 25ms: its systems, merges, observers, commands, and the components moved most |
| `--profile-ms <ms>` | the frame time `--profile` logs over, i.e. 16 for 60fps | [_/tst](../../src/_/tst/_.c) |
| `--maxnpcs` | every surface chunk spawns the most npcs, a worst case to profile (`tst perf_fly`) | characters |
| `--nouis` | no name labels or healthbars over characters, to compare | _/tst |
| `ZOX_VK_WORKERS=<n>` (env) | vulkan: at most n threads record parallel render systems (0: the main thread records all), to compare or debug | [vulkan](../../src/graphics/vulkan/fun/workers.c) |
| `ZOX_SAMPLE=<file>` (env) | samples the main thread's stack every 2ms, `bash bsh/tools/sample_report.sh <file> <binary>` shows where slow frames go (no perf needed) | _/flecs |
| `ZOX_SAMPLE_ALL=1` (env, with `ZOX_SAMPLE`) | samples every thread, one each 10ms of cpu time (workers: sides, meshing, lights, flecs iteration), `bash bsh/tools/sample_report.sh <file> <binary> 1` counts every frame | _/flecs |
| `zox_gl_sync=1` (env, windows dev builds) | a glFinish before every gl call: a crash in the driver's own thread then logs the gl calls before it and where they were made (addr2line), see [thread.c](../../src/graphics/opengl/dbg/thread.c) | graphics |
| `zox_tst_disable_post_effect=<blur\|vignette\|tint\|lids>` (env) | `gpu_restore`: removes one camera effect while isolating a restore failure | [rendering](../../src/rendering/tst/gpu_restore.c) |
| `--tst <name>` | runs one test, exits 0 on pass, 1 on fail | [_/tst](../../src/_/tst/_.c) |
| `--tst list` | prints every test name and exits | _/tst |
| `--maps` | draws the maps of 3 x 3 regions round region 0, 0 (height, biome, vegetation, town, lod, overview) as images and quits: a world of its own, no player, tunks only (`bash bsh/tools/maps.sh [--seed n] [--chunks]`, into `tst/maps`) | [towns](../../src/towns/dbg/maps_dump.c) |
| `--maps-chunks` | `--maps` with chunks too, for the top blocks map | towns |
| `--maps-full` | `--maps` with every tunk at full detail | towns |
| `--maps-regions <n>` | `--maps` of the regions n each way, no tunks | towns |
| `--maps-slice <x,z,x,z>` | `--maps` of a line through the land from the side, its chunks at full detail | towns |
| `--maps-seed <n>` / `--maps-out <folder>` | `--maps`' seed (666, the same seed draws the same maps) and where it writes | towns |
| `--portals-map <folder>` | which towns' portals lead to each other, as images, and quits (`bash bsh/tool.sh portals`, [tools.md](tools.md)); the seed is `zox_tst_seed` | [towns](../../src/towns/dbg/portals_map.c) |
| `--blocks <names>` | pictures of a realm's blocks and quits: a list of names, `all` or `items` (`bash bsh/tool.sh view_realm_blocks`, [tools.md](tools.md)) | [debug](../../src/debug/dbg/realm_blocks.c) |
| `--blocks-realms <n>` / `--blocks-out <folder>` | `--blocks`' realms, seeds 1 to n, and where it writes | debug |
| `--smash-view <folder>` | pictures of a new realm's smashable blocks being broken, with `--autostart`, and quits (`bash bsh/tool.sh view_smash`, [tools.md](tools.md)) | [vodes](../../src/vodes/dbg/smash_view.c) |
| `--view-music <seed>` | pictures of a realm's songs in the music editor and a summary, and quits (`bash bsh/tool.sh view_music`, [tools.md](tools.md)); `--view-music-out <folder>` where | [editor](../../src/editor/dbg/music_view.c) |
| `--dungeon-map` | writes 16 dungeon layouts as an image and quits: pure, no world (`bash bsh/tools/dungeon_map.sh [--seed n]`, into `tst/dungeons`) | [dungeons](../../src/dungeons/dbg/map.c) |
| `--dungeon-seed <n>` / `--dungeon-out <folder>` | `--dungeon-map`'s first seed (666, the same seed draws the same image) and where it writes (dungeons) | dungeons |
| `--poly-map` | writes a poly terrain's heights as an image (bsh/tools/poly_terrain.sh) and quits | terrains/poly |
| `--poly-seed <n>` / `--poly-out <folder>` | `--poly-map`'s seed (666) and where it writes (poly) | terrains/poly |
| `--tst-errors <n>` | fails a test once it logs this many errors (default 100) | _/tst |
| `--tst-timescale <f>` | scales test timeouts, i.e. 2 for slow software rendering | _/tst |
| `--tst-record <path>` | records the whole test to a gif there (`bash bsh/tst.sh <name> --record` makes it a video) | _/tst |
| `--blackplague` | damages every npc every 5s, a stress test for deaths and cleanup | [skills](../../src/skills/tst/plague.c) |

## Handy Combinations

```bash
# straight into a small world, quick to load
./zoxel-dev.bin --autostart --tiny --windowed

# play without touching your real saves
./zoxel-dev.bin --nosaves --autostart

# quiet, no npcs, for terrain work
./zoxel-dev.bin --autostart --nonpcs --nomusic --nosounds

# hunt a crash in npc deaths
gdb -batch -ex run -ex bt --args ./zoxel-dev.bin --autostart --blackplague
```

## Files the Game Uses

| Path | Holds |
|---|---|
| `~/.config/zoxel/settings.cfg` | settings (render distances, volume...) |
| `~/.local/share/zoxel/<realm>/` | a save: `seed.dat`, `player.dat`, edited `chunk_*.dat` files |
