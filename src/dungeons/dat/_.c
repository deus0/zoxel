// A dungeon's layout: its rooms and corridors as boxes of open space, from its seed alone (fun/layout.c)
//  - a box is an interior: the air inside. Its walls, floor and ceiling are the solid blocks round it, its wall
//    thick (2 to 5, the dungeon's, fun/geometry.c), so a corridor's box running into a room opens the room's wall
//  - boxes never come within a wall of each other but where they join: walls touch, never cut into air
//  - glow stones set in the walls' inner face light it (dungeon_box_lights), at full detail
//  - rooms sit in a grid of cells over the dungeon's zone, one room a cell, each crossing its cell's middle lines;
//    corridors join rooms in neighbouring cells along those lines, so each is straight
//  - rooms[0] is the entrance; every room is joined to it (a tree grown from it), a few corridors more make loops
//  - its way out (exit): stairs from the entrance room's wall up to the ground, a box a step; else a shaft straight up
//    from its middle; joined to the entrance alone (dungeon_room_surface)
//  - roles, from a stream of their own (dungeon_layout_roles): rooms where monsters spawn, treasure rooms with a chest
//    against a wall facing in; the farthest room from the entrance always treasure, the entrance neither
#define dungeon_rooms_max 32
#define dungeon_corridors_max 112      // its stairs too, a box a step
#define dungeon_cell 24                 // blocks along a grid cell
#define dungeon_cells_max 6             // cells along a side: a 128 block zone holds 5
#define dungeon_wall_min 2              // a dungeon's walls, floors and ceilings: blocks thick
#define dungeon_wall_max 5
#define dungeon_room_margin dungeon_wall_max  // blocks from a cell's edge to its room's inside: walls never overlap
#define dungeon_room_min 6              // a room's inside along x and z
#define dungeon_room_height_min 3       // a room's inside, up
#define dungeon_room_height_max 7
#define dungeon_corridor_width 2        // a corridor's inside, across
#define dungeon_corridor_height 3       // and up
#define dungeon_loop_chance 25          // percent of neighbouring rooms not yet joined that get a corridor
#define dungeon_room_surface 255        // its exit's second room: none, it ends at the ground
#define dungeon_stair_width 2           // its stairs: blocks across
#define dungeon_stair_height 4          // and up from each step (a block more than a corridor: no head bumped climbing)
#define dungeon_stairs_max 40           // steps at most: deeper and it's a shaft
#define dungeon_lights_max 24           // glow stones a box's walls hold at most
#define dungeon_light_spacing 7         // blocks between glow stones along a wall (a glow stone lights ~7 blocks)
#define dungeon_no_surface INT_MIN      // no ground above to reach: no shaft
#define dungeon_role_monsters 1         // a room's roles (room_roles), bits
#define dungeon_role_treasure 2
#define dungeon_monster_chance 60       // percent of rooms past the entrance where monsters spawn
#define dungeon_treasure_chance 20      // percent of rooms past the entrance, besides the farthest, with treasure
#define dungeon_monsters_max 4          // monsters a room spawns at most: one, and one more each 64 blocks of floor
#define dungeon_monster_floor 64

typedef struct {
    int3 min;   // its lowest corner, blocks
    int3 size;  // its blocks along each axis, all air
    byte wall;  // its walls' thickness, blocks (its dungeon's)
} DungeonBox;

// a chest: its block, the room it's in, its direction (block data's, a quarter turn about up: its model's front, +z,
//  turned to face into its room)
typedef struct {
    int3 at;
    byte room;
    byte direction;
} DungeonChestSpot;

typedef struct {
    DungeonBox rooms[dungeon_rooms_max];
    byte room_roles[dungeon_rooms_max];             // dungeon_role_ bits
    byte room_monsters[dungeon_rooms_max];          // monsters a monster room spawns
    DungeonChestSpot chests[dungeon_rooms_max];
    byte chests_count;
    byte rooms_count;
    DungeonBox corridors[dungeon_corridors_max];
    byte corridor_from[dungeon_corridors_max];     // the rooms a corridor joins (indices into rooms)
    byte corridor_to[dungeon_corridors_max];       // or dungeon_room_surface for a shaft
    byte corridors_count;
    byte wall;                                      // its walls' thickness (dungeon_wall_min to max)
    byte exit_first;                                // its exit's boxes: corridors from exit_first, exit_count of them
    byte exit_count;
    byte exit_stairs;                               // 1 stairs, 0 a shaft
} DungeonLayout;
