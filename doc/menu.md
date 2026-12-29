# The main menu

Behind the title and menus is a small realm of its own ([src/menu](../src/menu)): four dungeon halls
joined in a square, 3 m wide and 15 long, a pair of torches and a pair of lamps in each, dark between. They are overgrown
([dungeon growth](https://github.com/deus0/zox/blob/master/doc/design/blocks.md#dungeon-growth)). Someone walks round it and the menu is seen by their
eyes. Other games keep their own menus.

- **Its shape is a function** (`fun/`): what block a place is, the walk's eight places (each corner cut across, so a turn
  is taken walking). 3 x 2 x 2 chunks under a chunk parent, no terrain: nothing streams.
- **It asks for five steps**: its theme, shapes and bodies (the walker's), its blocks (`sys/blocks.c`: the dungeon blocks, lights and growth) and its halls. It never
  adds core `Generating`, which would start every module's.
- **Its [torches](https://github.com/deus0/zox/blob/master/doc/features/torches.md)** lean from both walls near one end of a hall, over eye height, its lamps are in them
  near the other. Its vines trail over walls, floor and ceiling (`menu_vines_at`). All are
  block voxes as in a game: its chunks have `CanVodes`, all a chunk needs for them to spawn and be lit, terrain or not.
- **Its growth** is a noise from the realm's seed (`menu_growth`): moss and vines where it's high, debris where it's low.
- **Nothing is saved**: it has no `FolderPath`, its chunks and walker are no Savers, and it's not the game's realm
  (`RealmLink`), so it's in no list of games.
- **The walker** is one of its people, a dressed humanoid with a body made as a game's are, on `ai`'s route (`RouteNext`). It's
  moved by the same forces as any npc and looks around as it goes (`npc_look_around`). In 2D the menu is seen from its head:
  the camera a child of it as a player's is (`seat_camera_on_character`), let go before the realm goes (`camera_detach`).
  Any character can be watched through so.
- **Its jelly** is the walker's pal (`spawn_menu_jelly`): it floats after a spot `menu_jelly_spot` ahead of them, a child of the walker, by its own
  strokes, so it falls back and catches up. Ahead as the menu is seen by the walker's eyes: behind them it was never seen
- **A headset stays still**: the rig is where every menu puts it, in the middle of one hall a metre off the nearer wall,
  the panels ahead. The walker is drawn and passes by, as past a ghost.
- **When**: made as the start or main menu opens with no game on, deleted once a game's load has faded the screen, made
  again back at the menu.
- `zoxel_menu_realm` 0 (`set/`) is the start cube as before.
- A theme's dark colours lit in full are still near black. So the blocks go part way to their hue's middle, the lamps sit
  one block over the floor, and the menu's vignette is lighter over it (`menu_realm_vignette`).
