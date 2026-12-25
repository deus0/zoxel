# Maps

The maps module draws the world on a map: a minimap on the player's canvas, the big pan and zoom menu map, and a view of the land round the player made from its tunks' top down colours. It places the player's arrow, the north "N", markers for other players and npcs, and the closest towns and dungeons on the map's edge.

## Components

| Name | What it holds |
|---|---|
| `MenuMap` | tag, the map menu's marker (its taskbar button) |
| `Map` | tag |
| `Minimap` | tag |
| `MapArrow` | tag |
| `MapCompass` | tag, its N points to (ins/compass.c) |
| `MapZoomButton` | tag, the big map's + and - (ins/zoom_buttons.c) |
| `MapPlaceLink` | link to a place's marker: a town, a dungeon (sys/place_marker.c) |
| `MapMarker` | tag, another player (its PlayerLink) or an npc (its CharacterLink) on the map (sys/marker.c) |
| `MapMarkerLinks` | links, an npc's markers go with it; deleted when the npc goes (on_unlink_MapMarkerLinks) |
| `MapMarkerVillager`, `MapMarkerMonster`, `MapMarkerCritter` | tags, an npc marker's style kinds (sys/npc_marker.c) |
| `MapZoom` | byte |
| `MapPosition` | int2 |
| `MapPiecePosition` | int2 |
| `MapView` | tag, a map's view: one texture of the land round the player, a texel blocks_per_texel blocks, redrawn as they move a texel (map_view_system) |
| `MapBlocksPerTexel` | byte |
| `MapTexelPixels` | float, a texel's pixels on its view |
| `MapDrawnAt` | int2, the block it was last drawn round |
| `MapDrawnBlocks` | byte, its blocks a texel when drawn |
| `MapDrawnVersion` | int, its terrain's TunkMapsVersion when drawn |
| `MapDrawnWhole` | byte, every tunk it shows had its colours |
| `MapDrawnTime` | double |

## Systems and events

| Name | File | What it does |
|---|---|---|
| `tunk_texture_system` | sys/tunk_texture.c | a map piece's texture: its tunk's top down colours, flipped as maps are |
| `map_initialize_system` | sys/spawn.c | spawns a map's pieces, its view, arrow and compass; adds or removes the Minimap to the Game UI |
| `map_position_system` | sys/update.c | updates the MapPosition from the player's camera StreamPosition2 |
| `map_view_system` | sys/view.c | redraws a MapView when the player moves a texel, a tunk's colours change, or a tunk it shows isn't there yet |
| `map_arrow_system` | sys/arrow.c | turns the player's arrow as they face and puts it on the view, on its edge when off it |
| `map_marker_system` | sys/marker.c | places markers (MapMarker) on their map view from world positions, off-map ones on its edge |
| `map_npc_marker_system` | sys/npc_marker.c | spawns an npc's marker as it comes into view, deletes it as it leaves or dies |

`player_state_minimaps` (eve/minimap.c) spawns or destroys the player's Minimap child of its canvas at play-begin and pause or respawn-begin; the zoxel game calls it from its player state (gam/zoxel/eve/_.c).

## Functions others use

There is no fun folder; the spawn functions and flip flags in `_.c`, ins/ and pre/ are used outside the module:

| Name | Where it is | Who uses it outside src/maps |
|---|---|---|
| `spawn_map` | ins/map.c | src/dungeons/sys/map_marker.c, src/towns/sys/map_marker.c, src/quests/tst/map_marker.c |
| `spawn_player_menu_map` | pre/menu.c | gam/zoxel/world/tst/maps/big_map.c |
| `spawn_map_npc_marker` | ins/npc_marker.c | src/quests/tst/map_marker.c |
| `spawn_map_place_style` | ins/place_marker.c | src/dungeons/sys/map_marker.c, src/towns/sys/map_marker.c |
| `minimap_size` | _.c | src/quests/ui/ins/tracker.c |
| `zox_maps_flip_x`, `zox_maps_flip_z` | _.c | src/debug/fun/tunks/heights.c, src/towns/tst/map_markers.c |

## Tests

- `map_pixel` (tst/map_pixel.c): a map moves per texel, keeps its land aligned, and redraws when a chunk changes
- `map_marker_edge` (tst/marker_edge.c): a place off the map put on its edge, the way it is (map_marker_fit)
- `map_markers` (tst/markers.c): the other players on a map: where they are from its player, a block as the view draws it
- `map_look` (tst/look.c): what a map view shows: round its player, or a big map panned and zoomed off them
- `map_pan` (tst/look.c): a big map's view panned and zoomed by the real system (map_view_system)
- `map_npc_markers` (tst/npc_markers.c): npcs near a map's player get a marker on it by kind, moved with them, gone as they go
- `map_compass` (tst/compass.c): the north "N" on a map (spawn_map_compass), on the side north is on
- `menu_map` (tst/menu_map.c): the big "Where Am I" map (spawn_map with MenuMap): a pan view that pans, zooms and widens
