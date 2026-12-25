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

