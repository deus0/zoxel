# Streaming

What streams round a terrain's streamers, coarse first, one queue for all: a streamer loads its level and those before it.
The streamer sits on or near a camera and links to the terrain it streams (`StreamLink`); its position becomes the
terrain's chunk grid position (`StreamPosition`), and terrain columns spawn nearest first. The frustum pass hides chunks
no camera sees; the end pass drops `Loading` once the near chunks are done. It uses transforms, chunks3, cameras and core only.

## Components

| Component | What it holds |
|---|---|
| `Streamer` | tag, the thing that streams: a camera or a stand-in |
| `StreamedChunk` | tag, a chunk the frustum pass has judged: seen or hidden |
| `StreamerLevel` | byte, the level it streams at: 0 continent, 1 region, 2 tunk |
| `StreamPosition` | int3, the chunk grid cell it streams round |
| `StreamPosition2` | int2, the same without y |
| `StreamLink` | tag, the streamer's terrain |
| `Stream` / `Stream2` | dirty flags: a streamer moved a chunk, or its land streams again |
| `StreamRow` | int, the next row of columns its terrain queues (centre first), -1 none |
| `StreamSwept` | int3, the StreamPosition its last sweep was from: a sweep starts when they differ |
| `StreamerFar` | byte, chunk columns it streams round it when fewer than terrain_lod_far, 0 all of those |
| `StreamEndEvent` | function component, called when a terrain's near chunks are done |
| `TerrainSpawnQueue` | a growable array plus an open-addressed hash of queued positions: `TerrainSpawnUpdate` (int2 position on its level's grid, int distance to the closest streamer in tunks, entity tunk, byte level, byte lod, double time, double queued) |
| `SettingNearRD`, `SettingFarRD`, `SettingVerticalRD`, `SettingNoLods`, `SettingNoFrustums` | tags, one per setting so an observer finds it by it, not its name |

## Systems and events

| Name | File | What it does |
|---|---|---|
| `stream_position_system` | `sys/stream_point.c` | update: turns each streamer's world position into its terrain's chunk grid position, keeping the old cell within a half block of an edge; adds Stream / Stream2 when it changes |
| `chunk_frustum_system` | `sys/frustum.c` | cameras pass: tests each chunk's bounds against every streaming camera's frustum, worked out from its place and lens, and sets `Invisible` on the turned ones, their meshes, block spawns and entities |
| `stream_end_system` | `sys/stream_end.c` | spawn: ends a terrain's `Loading` once every near chunk (RenderDistance <= terrain_lod_near) is loaded and the closest queued column is past it, then calls its StreamEndEvent |
| `streaming_settings_events` | `sys/settings.c` | on add: spawns the streaming settings on the app, and applies them when one is dragged (near/far RD, vertical RD, lods, frustums) |

## Functions others use

- `streamer_restream` (fun/restream.c): src/controllers/controllers3/eve/game_start.c, src/controllers/controllers3/game/town_placer.c, src/debug/fun/streaming.c, src/terrains/voxel/tst/streamers.c

## Tests

- `spawn_queue`: the terrain spawn queue keeps its positions hash in sync, a cleared queue accepts the same positions again, add/remove rounds end, closest first and every position comes out once
- `camera_frustum`: which boxes a camera sees (camera_sees_bounds), known boxes and seeded random cameras against the view projection
- `cull_look`, `cull_frame`: the chunks round a camera hidden and shown as it turns, on its own and in the frame it turns in
- `stream_end_gate`: the loading gate waits for every near chunk, not a percentage of them
- `stream_end_meshes`: a solid chunk isn't visible until its active terrain mesh is built and enabled
- `streamer_margin`: a half block margin keeps a streamer from re streaming across a chunk edge
