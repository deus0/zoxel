// A dungeon's layout: its rooms and corridors as boxes of open space, from its seed alone (fun/layout.c)
//  - a box is an interior: the air inside. Its walls, floor and ceiling are the solid blocks a block round it
//    (fun/geometry.c), so a corridor's box running into a room opens the room's wall where it crosses
//  - rooms sit in a grid of cells over the dungeon's zone, one room a cell, each crossing its cell's middle lines;
//    corridors join rooms in neighbouring cells along those lines, so each is straight
//  - rooms[0] is the entrance; every room is joined to it (a tree grown from it), a few corridors more make loops
//  - a shaft: a corridor up from the entrance room to the ground, joined to it alone (dungeon_room_surface)
#define dungeon_rooms_max 32
#define dungeon_corridors_max 64
#define dungeon_cell 24                 // blocks along a grid cell
#define dungeon_cells_max 6             // cells along a side: a 128 block zone holds 5
#define dungeon_room_margin 2           // blocks from a cell's edge to its room's inside: a wall and a gap of rock
#define dungeon_room_min 6              // a room's inside along x and z
#define dungeon_room_height_min 3       // a room's inside, up
#define dungeon_room_height_max 7
#define dungeon_corridor_width 2        // a corridor's inside, across
#define dungeon_corridor_height 3       // and up
#define dungeon_loop_chance 25          // percent of neighbouring rooms not yet joined that get a corridor
#define dungeon_room_surface 255        // a shaft's second room: none, it ends at the ground
#define dungeon_no_surface INT_MIN      // no ground above to reach: no shaft

typedef struct {
    int3 min;   // its lowest corner, blocks
    int3 size;  // its blocks along each axis, all air
} DungeonBox;

typedef struct {
    DungeonBox rooms[dungeon_rooms_max];
    byte rooms_count;
    DungeonBox corridors[dungeon_corridors_max];
    byte corridor_from[dungeon_corridors_max];     // the rooms a corridor joins (indices into rooms)
    byte corridor_to[dungeon_corridors_max];       // or dungeon_room_surface for a shaft
    byte corridors_count;
} DungeonLayout;
