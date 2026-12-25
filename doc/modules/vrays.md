# vrays

What a ray from a character hits in voxel terrain: vrays casts each raycaster's ray into the chunks its character is
linked to and records what it hit in `RaycastVoxelData`, and draws debug gizmos on the hit face. It reads characters'
`Position3D`, `Rotation3D` and `Bounds3D`, moves nothing and knows no blocks' looks.

## Components

| Name | What it holds |
|---|---|
| `Gizmo` | tag, marks a debug gizmo |
| `GizmoOwner` | tag, marks the owner a gizmo belongs to |
| `GizmoOwnerLink` | link, a gizmo to its owner, deleted with it |
| `RaycastVoxelData` | the walk's state: result, hit block and depth, current and last chunk/node/position (local, voxel, world), hit point and normal, distance |
| `RaycastRange` | float, how far its ray goes |
| `RaycastType` | byte, the kind of raycast |
| `RaycasterLink` | link, a character's raycaster, which links back to it (`CharacterLink`) |
| `RaycastAim` | float3, a point its ray aims at, without a camera |
| `CharacterRaycast` | plain struct in com/character.c: entity, distance, point, normal |

## Systems and events

| Name | File | What it does |
|---|---|---|
| `chunk3_raycast_system` | sys/chunk3_raycast.c | casts each raycaster's ray into the chunks it links to, writes `RaycastVoxelData`; skips rays with `raycasts.RaycastHanded` |
| `raycast_gizmo_system` | sys/raycast_gizmo.c | spawns debug gizmos (a quad at the hit face, the ray's line) on `GizmoOwner` entities; main thread, spawn phase |
| `raycaster_spawn_event` | eve/_.c | on add of `chunks3.LinkChunk`: a character without a valid `RaycasterLink` gets `spawn_raycaster` |

## Functions others use

fun/raycaster.c has four `static inline` helpers, visible to the whole build (one translation unit); fun/raycast.c and
fun/place.c are empty.

| Function | Used outside src/vrays |
|---|---|
| `raycast_of` (an entity's ray, NULL if it casts none) | controllers3, controllers, debug, huds, items, skills, vodes, xr and gam tests |
| `raycast_range_of` (its caster's `RaycastRange`) | debug, items, skills, vodes, xr and gam tests |
| `raycaster_of` (what casts for an entity) | actions, vodes, xr |
| `raycast_owner` (who a caster casts for) | portals/sys/raycast.c |

## Tests

| Name | What it checks |
|---|---|
| `raycast_stability` | small camera moves near block and chunk boundaries never skip a solid floor; 256 near-vertical rays over one chunk all hit the floor and its block |
| `raycast_unloaded` | a ray leaving its chunk into an unloaded one hits nothing, not the chunk it left behind; a ray down from the same spot hits the floor |
| `perf_voxel_rays` | rays through voxel chunks (raycast_voxel_node), as a player's aim and an npc's sight cast them: every reach ray hits the floor, level, sky and character rays end as they should; benchmarks ns a ray |
