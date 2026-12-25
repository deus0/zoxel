# Players

Who plays: the local players, their join and leave in local coop, their place (spawn, home) and their state
(loading, playing, paused, respawning). The game's state changes push each player's state on, and the state picks
the player's input map.

## Components
| Name | What it holds |
|---|---|
| `Player`, `PlayerCharacter`, `Player2`, `Player3` | tags: a player, its character, the 2D and 3D game modes |
| `PlayerState` | byte: the player's state |
| `PlayerStateDirty` | state: the Dirty cycle on the state |
| `PlayerStateTarget` | byte: the next state, set from observers, applied and removed by `player_state_system` |
| `PlayerStateTimer` | double: when a timed state started |
| `PlayerRespawn` | double |
| `SpawnPosition` | float3: where a new game's character spawns, not in a town |
| `HomePosition` | float3: a bed respawn, or an npc's leash point; saved (`Saved`) |
| `PlayerLinks`, `PlayerLink` | links to many players, from a game |
| `PlayersReady` | tag: the app is booted with its players |

## Systems and events
| Name | File | What it does |
|---|---|---|
| `player_game_state_event` | sys/game.c | on a game's state change, sets each child `Player`'s `PlayerStateTarget`: the end to the_end, a terrain spawn to loading, none to main_menu_begin, paused to pause_begin, resumed to resume_begin |
| `player_state_system` | sys/state.c | applies `PlayerStateTarget` and removes it; times pause_begin, resume_begin and respawning; steps the simple next states (loading to starting, play_begin to playing, ...) |
| `player_input_map_event` | eve/_.c | on `PlayerState` added: gameplay's map when playing, the menus' when paused, neither in any other state |
| `player_input_map_set_event` | eve/_.c | the same on a state set with no Dirty (asleep in a bed, a chest open) |

## Functions others use
- `join_player`, `unjoin_player` (fun/_.c): a player joins with a device or leaves and its devices go back to the
  first player; used by `src/huds/sys/player_join.c`
- `spawn_devices_on_app` (fun/_.c): spawns the keyboard, mouse and touchscreen on the app, gamepads too with SDL;
  used by `src/main.c` and `src/huds/tst/fixture.c`
- `spawn_players`, `on_boot_players`, `add_player` are used only inside the module

## Tests
None registered in the module. tst/_.c holds two helpers other modules' tests use:
`zox_tst_respawn_fast_forward` (fast-forwards a respawning player's timer; used by
`gam/zoxel/characters/tst/stats/player_respawn.c`, `gam/zoxel/blocks/tst/vodes/beds.c`, `src/controllers/tst/navigator_inventory.c`)
and `zox_tst_world_setup` (sets a world up with no players; used by tests in items, npcs, sky, terrains/voxel
and vodes3).
