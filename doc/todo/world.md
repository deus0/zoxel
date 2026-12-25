# World
Terrain, generation, towns, blocks, textures, models: features to do, by module. The near queue is in [next.md](next.md).

## Terrain and Chunks
- Marching cubes terrain meshes as an option (smooth terrain), as a test first
- Water (the block, its rippling texture and blended meshes are in, tst water_block; the sea, lakes, flowing and
  swimming are done, doc/features/water.md)
	- rivers
	- play test water levels: dig by a lake, pour water down a hill, take a source away (does it look right as it
	  drains? the falling column's sides)
	- play test swimming: sinking speed, the stroke up, climbing out onto a shore, the underwater fog's thickness
- Don't change the streamed chunks while the player's body overlaps a chunk edge; wait until it doesn't
- Chunks with a save file: flag them, then load their contents a lod level at a time
- A seed per chunk, so npcs spawn the same every time a chunk loads: seeded from the chunk's place already (npcs/sys/spawn.c), a test of it left
- Stream a region only at a new game's start, just enough to place the first town and spawn the player

## Land by its levels
The land made by causes, a level at a time (2026-12-23, [terrain_shapes.md](../plans/terrain_shapes.md)). In order, each lands
alone. Its prototype is on the `terrain-shapes` branch.
1. [ ] continents, a module of their own (src/continents): 32 x 32 regions each, over the regions
	- [x] the entity, found by its position (ContinentLinks), on the stream queue just before the regions that need it
	- [x] plates: a few seeded points a continent, land or sea, each with a drift
	- [x] its maps from them, a cell a region: base height, coast, uplift (bsh/tools/continents.sh draws them)
	- [x] the land's height reads them: oceans, plains, high land (heights/fun/land.c, tst land_heights). Towns and roads keep off
	  the open sea, a dungeon with no way in isn't made
	- [x] the maps tool draws a whole continent (--regions 16), and pictures of its land (--view)
2. climate on the continent, biomes read it
	- [x] a warm side and a cold side a continent, colder on high land; rain by one wind off the sea, dropped over rising land
	  (continents/fun/climate.c, tst continent_climate). A column's biome is the one whose climate is nearest (BiomeClimate)
	- [ ] in degrees and percent (about -20 to 45, 0 to 100): water freezes and snow lies under 0, instead of at a fixed height
3. [ ] rivers: basins on the continent, branches in the region, agreed where they cross a region's edge; road bridges
4. [ ] ranges where plates close, ridges where they slide (next, 2026-12-23)
	- [x] a mountain map in the maps tool (regions_mountain), ranges where plates close, pointed ridged peaks
	  (doc/features/mountains.md)
	- [ ] a mountain is a landmark: a name, a place on the map, foothills round a range
	- [ ] taller ones: they stop at the world's top, about 25 blocks over the plains
	- [ ] higher level monsters live on them, higher up the stronger
5. [ ] rocks and land rules in the realm's data: cliffs, bare rock, soil, gorges by cause
6. [ ] hollows and arches by rock and rivers
7. [ ] lakes in dips, dunes, sea cliffs, cones
8. [ ] taller land, and a far layer drawn from the continents' and regions' maps
- [ ] territories on the continent, a race each (catmen, orcs and more, in the realm's data): a new game starts in a town of
  one, the seed picks which (2026-12-23). After step 1's land, its data and rules to settle first; races is an empty
  module now, and the town is picked among the regions loaded round the middle (controllers3/game/town_placer.c)
- [ ] resources on the continent (2026-12-24): which ores and how much lie in each region, more where plates close. Cities and
  towns stand by mines for them, coins, forges and trade follow, a town's own goods come from what lies round it. Till then
  a mild region beside high ground counts as good for a mine (towns/fun/settled.c)
- [ ] a single column stands as a spike now and then where it alone reaches the next ledge

## Generation, Biomes and Regions
- Population: more info per tunk (who lives there, how many)
- WetChunk (2026-12-23): a tag on a chunk that holds water, set as landfill writes it, kept right by edits and flow. Who asks
  for water a block at a time looks only in those: bodies swimming, the underwater camera, water's meshes, later fish and boats
- Meaningful names (later, 2026-12-23): towns, people and places named for what they are (a port, a founder, a race's
  language), over the names module's seeded ones
- More natural grass and mushroom placement
- Dungeon zones: a zone like mountains and towns, where a dungeon core spawns and slowly builds its dungeon
	- its blocks later: a mossy look, patterns grown from a texture (wfc)
	- its layout (rooms, corridors, a shaft) is generated and carved into chunks ([dungeons.md](../modules/dungeons.md)):
	  monster rooms and treasure chests placed, chests open (lid, items window, loot); next, chest contents saved,
	  other room shapes and levels, stairs, light, doors, traps and the core's growth
	- a dungeon entity exists only inside a region at SimulationLod 0 (the player's region and those next to it)
- Structures across chunks: trees stay in their tunk by design (cells line up with tunks), their trunks and
  canopies cross chunks vertically fine (tst vegetation_across), but anything bigger than a cell (big trees,
  ruins, houses) needs planning before chunks draw it: place it in its region (regions/fun/place.c), each chunk
  draws the voxels of the structures overlapping it, like towns into tunks (regions/fun/tunk.c)
- `--findtree`: the player character walks to the nearest tree on its own, with the npc ai's move to a target, so
  npcs can use it too (find a tree, a home, food) and a test can watch it get there
- Caves ([modules/caves.md](../modules/caves.md), Next): cheese and spaghetti noise carving, then water, lava, ores and
  monsters (the worms are in). Highways don't know them: one can pave over a mouth or cut into a tunnel's roof
- Biomes use their climate: hot ones drier blocks, cold ones snow on top, moisture sets vegetation density
- Tune zox_biome_blend (the climate distance a blend fades over, 0.035 now) by eye in game
- A biome's colours based on the biomes before it, so each stands out
- A biome map per region, to coordinate what's placed in it
- Regions: destroyed when out of range, lod levels, links to their towns and mountains
- Lookout towers round the map: big, scary, with monsters
- Bred block populations: a fullscreen scroll view of spinning vox models (render textures), each one of a
  population that breeds by rules; the final population becomes the biome's blocks
- Realm colour themes: colour picking centralized in the realm, a theme picked per realm, colours given to
  entities and blocks from it

## Towns
- A new world's first region can have no town (seed 8: no dry room for its city or a village), though a game should start
  by a city (2026-12-25)
- Portal houses (2026-12-25, in: [portals](../modules/portals.md#between-towns)): play test how they look and feel, and say where one leads (its sign only
  says Portal)
- play test: make towns feel more natural (less grid like)
- Windows in homes: a transparent block light passes through, in some home types only; for now, holes as windows
- Town age: older towns are flatter (heights), bigger, with more buildings
- Homes: tilted foundations for poor npcs (homes stand level now)
- Homes: keep their door steps clear of neighbours (two homes close by, steps meet the other's levelled ground)
- Regions as top level data (2026-11-22):
	- regions unload like tunks (they stay once spawned now): spawn the 2 regions round the streamer (now: the 3 x 3
	  round each streamed tunk's region, for highways), with lod levels like tunks
	- tunks drawn before a region 2 away came see none of its towns (highways at the stream's edge can differ)
- Town walls more organic (2026-11-22): the wall is a rounded rect with a little noise now (fun/town.c town_shape),
  still reads too regular. Next: grown from the seed, a blob of overlapping district rects (a core round the square,
  districts grown off it and each other), the wall the band in from its outside edge, the edge wobbled a block or two
  (town_shape_depth's API stays: homes, roads, lamps and the gate already use it)
- Roads and highways: bridges over water (a causeway now, the ground filled up to the water's top); highways go round
  mountains by dropping nodes and links (a gap in the lattice), links could bend round instead; npcs walking them
  between towns; the lattice's links are straight lines, bend them at a midpoint by noise
- Street lamps: firefly particles round their heads (regular ones for now); a rounder model (think Hollow Knight)
- Multi room homes: inner walls splitting a home into rooms, doors between them, rooms sized by the home
- InTown for every character (in_town_system is players only now): town buffs, villagers knowing their town
- Heights averaged between neighbouring chunks in towns
- Homes' blocks linked from the town (floor, roof, wall, door), and homes built of different materials
- A road from the town's middle to its gate
- Thicker walls, gates that overhang more
- The spawn and respawn point inside a home, facing out the door
- Villagers: a tag for npcs living in a town, and roles (a mayor..), a jobs module
- Districts (design/towns.md): housing, trade, industrial, slums, nobles; each its own homes, look and people, as data
- A town square at the heart, with market stalls (traders selling the town's goods)
- Signposts at crossings, pointing the way to districts, the square, the guild, the gate
- Town themes and levels: each town's theme, level, industries and local specialty from its seed, as data
- Clothing cultures: a town's people dressed in its own styles (equipment colours and parts by the town)
- Adventurers guild: a building in town, general quests that pay coin (kill slimes, gather, deliver)
- Coin: earned by quests, spent on food and on better gear from blacksmiths and other trades

## Blocks
- play test: particles when you hit blocks (see block destruction below)
- Rotate a bed or door before placing it (a key or the wheel); placing turns it to your facing now (52d6d0b3d)
- Multi blocks (beds, doors):
	- beds: sleeping lies you down, the eyes close, "Wake" stands you up (vodes/beds); play test it
		- the climb onto it with the bones (ik): pushing up with the arms, a leg up onto the mattress
		- npcs sleep in their homes' beds (character_sleep / character_wake)
		- sleeping skips the night, sets your respawn point to the bed, heals while asleep
	- play test doors (right click opens and closes them, vodes/doors): the swing's direction (to its back, away from
	  whoever placed it), the creak and the shut, walking through; it's passable as soon as it starts opening and
	  solid as soon as it starts closing (someone in the doorway is pushed out)
	- npcs open doors
	- a door's collider follows its mini voxels as it swings (bugs.md has it swinging through blocks)
- Grass sways more as you walk through it, with better pass-through sounds
- Block destruction:
	- hit a block's side and its popups fly out that way
	- better popups: curved paths, changing colour
- Tall grass: a second block, tall_grass, its model 2-3 blocks tall sometimes
	- a world model (minivox or blockvox) linked to several voxels
	- needs multi chunk vox models
- Strange names for blocks; the label shows the soil type
- Soil models: a random chance to shift the colour as it digs down
- Better dirt and wood models; a town dirt model (stone like, rounded pebbles); variant models for more block voxes
- Power (doc/modules/blocks.md, ActiveOctree): manawires and power generator blocks. A PowerOctree beside the
  ActiveOctree (worked out on load, not saved, as light is): power spreads from generators through wires, and
  switches doors, lamps and gravity cubes; a coarse lod reads its children's max

## Textures from node graphs (doc/plans/texture_nodes.md: fill, frame, icon, arrow, plus, water done)
- Speed: a node costs about two frames (a frame graph ~14, a hovered button's colour shows that late): later flatten a
  texture graph into one gpu compute pass (its nodes a shader's steps); a cpu time budget running nodes within a frame
  works but can be slow
- End says whose work it was: a texture regenerated mid run, the old step's End can end the new process's step
- ui3_occlusion only passed by taking its shot before its frame was drawn: waiting for it (as it does now), a 3D ui
  under the ground shows through (the old code fails the same with 30 frames' wait): a real depth bug to find
- Texture graph cpu: pins looked up by name each draw, ~9 process variables made per run (3.4x the old cpu,
  texture_nodes.md "Performance"): cache a node's pins, set only the variables that differ from the graph's
- An icon's radius per texture (IconRadius went, every icon had the default): a "radius" pin, as "corner"
- Graphs of more than one texture (layers, masks): scratch textures the process owns, the output node copying in

## Models and Vox
- Node graph variables, set per process: i.e. a head blueprint's l_eye_size and r_eye_size feeding its paint
  sphere's fill node through an input node
- Slimes by wave function collapse, like pengus and chooks: one blueprint for all three slimes, each its own inputs
  to the wfc node (needs node graph variables, above), the original slime one of the variants; keep it within the
  architecture's rules
- Hats by wave function collapse, made to fit the heads (magic equipment in the story)
	- import the flower, make 8 variations from it by its seed and wfc
	- see how flowers use variant models (model groups)
- A chicken man head: like the human one, red and white or similar hue contrast, a mohawk or feather, a beak.
  Iterate its blueprint with tst model_views
- A node process entity shifts its seed as it runs, so each node gets a different random
- A size node with min and max, shifted to the model's depth: one blueprint for every slime size, no float3 ratio
  when spawning models; blueprints vary their size by seed with it
- Paint detail: clamp options for tiny details
- Then npcs (ai) spawning chickens and cookies
- A spawn spots node, for some variation
- Vox frames: a model swaps between several voxes (animation)
- Voxel item textures 2 pixels larger: one pixel of outline, one of air
- Decay animation: an instanced vox turns unique so parts come off it a piece at a time; reversed, it turns back to
  instanced at the end
