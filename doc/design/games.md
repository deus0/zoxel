# Games

The games of [gam](../../gam), all on one engine. Each is a place to try and refine one kind of game: what it needs goes
in the engine, the game itself is data and rules. How to make one: [newgame.md](../howto/newgame.md).

| Game | View | What it is | What it refines | State |
|---|---|---|---|---|
| zoxel | 3D, first and third person, VR | the voxel rpg ([overview.md](overview.md)) | everything | playable |
| zixel | 2D, from the side | a platformer: run and jump, digging later | tilemaps, 2D physics, gravity and jumping | hills to walk, run and jump over; solid tiles |
| zwarm | 2D, from above | swarms closing in, one hero among them | tilemaps, topdown walking, many 2D characters at once | open land to walk, water and rock in the way |
| zeland | 3D, third person | smooth land to wander | terrain without voxels, its physics | a walk about an island, rocks to pick up |
| zedit | windows | the editor | the editor's windows, docks and node graphs | opens on its windows |

## 2D: zixel and zwarm
The two share everything that isn't the point of view: tile blocks, chunks of tiles, the tilemap, the 2D character,
its camera. A thing only one needs is still an engine module when it's general (gravity, a swarm's steering); what a
tile is and where the land goes is the game's.

| | zixel | zwarm |
|---|---|---|
| Up on the screen | up | north |
| Gravity | yes | none |
| The world | columns of ground, air over them | ground everywhere, no air |
| In the way | every tile that's solid | water and rock |
| Camera | close, on the character | further out, to see what's coming |


## zoxel's main menu

Behind the title and menus is a small realm of its own ([gam/zoxel/menu](../../gam/zoxel/menu)): four dungeon halls
joined in a square, lamps low in their walls, dark between them. Someone walks round it and the menu is seen by their
eyes. Other games keep their own menus.

- **Its shape is a function** (`fun/`): what block a place is, the walk's eight places (each corner cut across, so a turn
  is taken walking). 2 x 2 x 2 chunks under a chunk parent, no terrain: nothing streams.
- **It asks for three steps**: its theme, its blocks (the three dungeon blocks and the glow stone) and its halls. It never
  adds core `Generating`, which would start every module's.
- **Nothing is saved**: it has no `FolderPath`, its chunks and walker are no Savers, and it's not the game's realm
  (`RealmLink`), so it's in no list of games.
- **The walker** is a character with a plain model on `ai`'s route (`RouteNext`), moved by the same forces as any npc. It
  doesn't hop. In 2D it isn't drawn: the camera eases after its eyes, a child of it (`follow_pose_system`).
- **A headset stays still**: the rig is where every menu puts it, in the middle of one hall a metre off the nearer wall,
  the panels ahead. The walker is drawn and passes by, as past a ghost.
- **When**: made as the start or main menu opens with no game on, deleted once a game's load has faded the screen, made
  again back at the menu.
- `zoxel_menu_realm` 0 (`set/`) is the start cube as before. The test level sets it, so tests at the menu don't load it.
- A theme's dark colours lit in full are still near black. So the blocks go part way to their hue's middle, the lamps sit
  one block over the floor, and the menu's vignette is lighter over it (`menu_realm_vignette`).
