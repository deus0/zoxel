# launch args report: every arg, where parsed, migration to per-arg entities (doc/todo/next.md:89)

Today each module spawns its args and one observer funnels them into a single process_arguments_* strcmp chain. Target: per-arg entity + observer like apps' --window (src/apps/_.c:44,46; also huds --continue src/huds/_.c:45,47): static entity arg from spawn_launch_arg, observer filters via zox_get_link(world, request, ArgLink). Two-owner dispatch test: src/_/tst/launch_args.c:43.

| module | n | registered | parsed | pattern |
|---|---|---|---|---|
| _/args core | 4 | src/_/args/_.c:155 | raw --help/-h --verbose --tst src/_/args/_.c:15; process_arguments_flecs src/_/_.c:30 | raw + batch |
| _/tst | 6 | src/_/tst/_.c:513 | process_arguments_tst src/_/tst/_.c:436; test dispatch src/_/tst/launch_args.c:43 | batch |
| apps | 22+1 | src/apps/_.c:94 | process_arguments_apps src/apps/fun/arguments.c:1 | batch + --window per-arg src/apps/_.c:44 |
| apps/sdl | 4 | src/apps/sdl/_.c:40 | observer src/apps/sdl/_.c:24 | batch |
| bones | 1 | src/bones/_.c:42 | process_arguments_bones src/bones/fun/debug.c:11 | batch |
| characters | 4 | src/characters/_.c:34 | process_arguments_characters src/characters/set/_.c:5 | batch |
| debug | 2 | src/debug/_.c:36 | observer src/debug/_.c:38 + src/debug/ins/commands.c:51 + src/debug/ins/ui.c:360 | batch, 3 observers |
| dungeons/dbg | 3 | src/dungeons/dbg/_.c:15 | process_arguments_dungeon_map src/dungeons/dbg/map.c:16 | batch |
| games | 1 | src/games/_.c:54 | process_arguments_games src/games/dat/rules.c:7 | batch |
| huds | 2 | src/huds/_.c:65,67 | process_arguments_huds src/huds/fun/terminal.c:1 | batch + --continue per-arg src/huds/_.c:45 |
| inputs | 1 | src/inputs/_.c:68 | process_arguments_inputs src/inputs/_.c:35 | batch |
| lights | 2 | src/lights/_.c:42 | process_arguments_lights src/lights/_.c:10 | batch |
| models | 4 | src/models/_.c:103 | process_arguments_voxes src/models/fun/_.c:82 | batch |
| musics | 1 | src/musics/_.c:45 | process_arguments_musics src/musics/fun/_.c:6 | batch |
| networking | 8 | src/networking/_.c:50 | process_arguments_networking src/networking/fun/_.c:11 | batch |
| post_processing | 8 | src/rendering/cameras/post_processing/_.c:45 | process_arguments_post_processing src/rendering/cameras/post_processing/fun/terminal.c:1 | batch |
| rendering | 6 | src/rendering/_.c:81 | process_arguments_rendering src/rendering/fun/terminal.c:1 | batch |
| saves | 1 | src/saves/_.c:105 | process_arguments_saves src/saves/fun/terminal.c:5 | batch |
| skills | 1 | src/skills/_.c:39 | process_arguments_skills src/skills/tst/plague.c:7 | batch |
| sounds | 2 | src/sounds/_.c:45 | process_arguments_sounds src/sounds/fun/terminal.c:1 | batch |
| stats | 1 | src/stats/_.c:51 | process_arguments_stats src/stats/_.c:27 (static) | batch |
| poly_terrains | 3 | src/terrains/poly/_.c:43 | process_arguments_poly_terrains src/terrains/poly/dbg/_.c:6 | batch |
| voxel_terrains | 13 | src/terrains/voxel/_.c:80 | process_arguments_terrain src/terrains/voxel/fun/terminal.c:24 | batch |
| towns | 4 | src/towns/dbg/_.c:31 | process_arguments_maps_dump src/towns/dbg/maps_dump.c:251 | batch |
| ui | 4 | src/ui/_.c:83 | observer process_launch_ui src/ui/_.c:84 | batch |
| xr | 3 | src/xr/_.c:87 | process_arguments_xr src/xr/sim/_.c:26 | batch |

Pure consumers, no registration, nothing to migrate: settings/_.c:15, actions/eve/_.c:6.

## Migration order, smallest first

Each move touches: the module's registration (spawn_launch_args -> per-arg spawn_launch_arg, static entity arg), its observer (filter by ArgLink), and its process_arguments_* chain split into per-arg handlers reading zox_get(request, ArgText)->value (apps --window is the model).

1. 1 arg each: bones, games, musics, saves, skills, stats, inputs (7 modules) - one entity + observer each; huds --autostart joins its --continue observer.
2. 2 args: lights, sounds, debug (debug: fold its 3 observers into per-arg handlers).
3. 3 args: dungeons/dbg, poly_terrains, xr.
4. 4 args: apps/sdl, characters, models, towns, ui.
5. 6 args: rendering, _/tst (test args feed bsh/tst.sh, src/_/tst/check.c:34).
6. 8 args: networking, post_processing.
7. 13 args: voxel_terrains (its 13 args are meshing presets; group by handler, not one per preset).
8. 23 batch: apps last, keeping --window as the standing example. Raw-parse outliers (--help/-h, --verbose, --tst, src/_/args/_.c:15) stay raw: they run before entities exist.
