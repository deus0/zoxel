// A dungeon's graph and its boxes, from its seed alone (dat/_.c): pure, no world, the same seed the same layout
//  - dungeon_layout: rooms in a grid over its zone, a tree of corridors grown from its entrance, then loops
//  - dungeon_layout_shaft: a shaft from the entrance room up to the ground (its height asked by the spawner)
//  - every draw from one seeded stream (maths seed_next), so nothing else running changes it (tst dungeon_layouts)

static inline int3 dungeon_box_max(const DungeonBox* box) {
    return (int3) { box->min.x + box->size.x - 1, box->min.y + box->size.y - 1, box->min.z + box->size.z - 1 };
}

// the grid over a zone: cells along x and z, and its first block (the grid centred in the zone, inside it)
static inline int2 dungeon_grid_cells(byte2 zone) {
    return (int2) { int_clamp(zone.x / dungeon_cell, 1, dungeon_cells_max), int_clamp(zone.y / dungeon_cell, 1, dungeon_cells_max) };
}

static inline int2 dungeon_grid_origin(int2 center, int2 cells) {
    return (int2) { center.x - cells.x * dungeon_cell / 2, center.y - cells.y * dungeon_cell / 2 };
}

// a cell's middle line along an axis, the first of a corridor's blocks across it
static inline int dungeon_cell_middle(int cell_start) {
    return cell_start + dungeon_cell / 2 - dungeon_corridor_width / 2;
}

// a room's inside along one axis of its cell: inside the cell's margins, across its middle line (where corridors run)
static inline void dungeon_room_span(uint* rng, int cell_start, int* min, int* size) {
    const int low = cell_start + dungeon_room_margin;
    const int high = cell_start + dungeon_cell - 1 - dungeon_room_margin;
    const int middle = dungeon_cell_middle(cell_start);
    *size = seed_next_range(rng, dungeon_room_min, high - low + 2);
    const int from = int_max(low, middle + dungeon_corridor_width - *size);
    const int to = int_min(middle, high - *size + 1);
    *min = seed_next_range(rng, from, to + 1);
}

static inline byte dungeon_add_room(DungeonLayout* l, uint* rng, int2 origin, int2 cell, int floor_y) {
    DungeonBox* room = &l->rooms[l->rooms_count];
    dungeon_room_span(rng, origin.x + cell.x * dungeon_cell, &room->min.x, &room->size.x);
    dungeon_room_span(rng, origin.y + cell.y * dungeon_cell, &room->min.z, &room->size.z);
    room->min.y = floor_y;
    room->size.y = seed_next_range(rng, dungeon_room_height_min, dungeon_room_height_max + 1);
    return l->rooms_count++;
}

// a straight corridor joining rooms a and b, in neighbouring cells: along the line through both cells' middles,
//  from a block inside one room to a block inside the other, through both their walls
static inline void dungeon_add_corridor(DungeonLayout* l, byte a, byte b, int2 cell_a, int2 cell_b, int2 origin, int floor_y) {
    if (l->corridors_count >= dungeon_corridors_max) {
        return;
    }
    // ordered along the axis they're neighbours on
    if (cell_b.x < cell_a.x || cell_b.y < cell_a.y) {
        const byte swap = a;
        a = b;
        b = swap;
        const int2 swap_cell = cell_a;
        cell_a = cell_b;
        cell_b = swap_cell;
    }
    const int3 a_max = dungeon_box_max(&l->rooms[a]);
    const int3 b_min = l->rooms[b].min;
    DungeonBox* corridor = &l->corridors[l->corridors_count];
    corridor->min.y = floor_y;
    corridor->size.y = dungeon_corridor_height;
    if (cell_a.x != cell_b.x) {
        corridor->min.x = a_max.x;
        corridor->size.x = b_min.x - a_max.x + 1;
        corridor->min.z = dungeon_cell_middle(origin.y + cell_a.y * dungeon_cell);
        corridor->size.z = dungeon_corridor_width;
    } else {
        corridor->min.z = a_max.z;
        corridor->size.z = b_min.z - a_max.z + 1;
        corridor->min.x = dungeon_cell_middle(origin.x + cell_a.x * dungeon_cell);
        corridor->size.x = dungeon_corridor_width;
    }
    l->corridor_from[l->corridors_count] = a;
    l->corridor_to[l->corridors_count] = b;
    l->corridors_count++;
}

static inline byte dungeon_joined(const DungeonLayout* l, byte a, byte b) {
    for (byte i = 0; i < l->corridors_count; i++) {
        if ((l->corridor_from[i] == a && l->corridor_to[i] == b) || (l->corridor_from[i] == b && l->corridor_to[i] == a)) {
            return 1;
        }
    }
    return 0;
}

static const int2 dungeon_directions[4] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };

// a dungeon in a zone (its middle, its size) with its floor at floor_y (the lowest air), no shaft yet
void dungeon_layout(DungeonLayout* l, uint seed, int2 center, byte2 zone, int floor_y) {
    l->rooms_count = 0;
    l->corridors_count = 0;
    uint rng = seed_stream(seed, 1);
    const int2 cells = dungeon_grid_cells(zone);
    const int2 origin = dungeon_grid_origin(center, cells);
    const int cells_count = cells.x * cells.y;
    byte cell_room[dungeon_cells_max * dungeon_cells_max];
    int2 room_cell[dungeon_rooms_max];
    memset(cell_room, 255, sizeof(cell_room));
    const int target = int_min(cells_count == 1 ? 1 : seed_next_range(&rng, int_max(2, (cells_count + 1) / 2), cells_count + 1), dungeon_rooms_max);
    // the entrance, then rooms grown from rooms already joined to it: a tree, every room reachable
    const int entrance = seed_next_range(&rng, 0, cells_count);
    room_cell[0] = (int2) { entrance % cells.x, entrance / cells.x };
    cell_room[entrance] = dungeon_add_room(l, &rng, origin, room_cell[0], floor_y);
    for (int attempt = 0; attempt < 64 * cells_count && l->rooms_count < target; attempt++) {
        const byte from = seed_next_range(&rng, 0, l->rooms_count);
        const int2 cell = int2_add(room_cell[from], dungeon_directions[seed_next_range(&rng, 0, 4)]);
        if (cell.x < 0 || cell.y < 0 || cell.x >= cells.x || cell.y >= cells.y || cell_room[cell.x + cell.y * cells.x] != 255) {
            continue;
        }
        room_cell[l->rooms_count] = cell;
        const byte room = dungeon_add_room(l, &rng, origin, cell, floor_y);
        cell_room[cell.x + cell.y * cells.x] = room;
        dungeon_add_corridor(l, from, room, room_cell[from], cell, origin, floor_y);
    }
    // loops: neighbouring rooms not yet joined, some joined
    for (int y = 0; y < cells.y; y++) {
        for (int x = 0; x < cells.x; x++) {
            const byte a = cell_room[x + y * cells.x];
            if (a == 255) {
                continue;
            }
            for (byte d = 0; d < 4; d += 2) {
                const int2 cell = int2_add((int2) { x, y }, dungeon_directions[d]);
                if (cell.x >= cells.x || cell.y >= cells.y) {
                    continue;
                }
                const byte b = cell_room[cell.x + cell.y * cells.x];
                if (b != 255 && !dungeon_joined(l, a, b) && seed_next_chance(&rng, dungeon_loop_chance)) {
                    dungeon_add_corridor(l, a, b, (int2) { x, y }, cell, origin, floor_y);
                }
            }
        }
    }
}

// the column (x, z) a shaft rises from: its 2 x 2 blocks' first, in the entrance room's middle
static inline int2 dungeon_shaft_column(const DungeonLayout* l) {
    const DungeonBox* room = &l->rooms[0];
    return (int2) { room->min.x + room->size.x / 2 - 1, room->min.z + room->size.z / 2 - 1 };
}

// a shaft from the entrance room's ceiling up through the ground at surface_y (its top block), 1 if added
byte dungeon_layout_shaft(DungeonLayout* l, int surface_y) {
    if (!l->rooms_count || surface_y == dungeon_no_surface || l->corridors_count >= dungeon_corridors_max) {
        return 0;
    }
    const int top = dungeon_box_max(&l->rooms[0]).y;
    if (surface_y <= top) {
        return 0;
    }
    const int2 column = dungeon_shaft_column(l);
    // from the room's top air block, through its ceiling and the rock, to a block over the ground
    l->corridors[l->corridors_count] = (DungeonBox) { { column.x, top, column.y }, { 2, surface_y + 2 - top, 2 } };
    l->corridor_from[l->corridors_count] = 0;
    l->corridor_to[l->corridors_count] = dungeon_room_surface;
    l->corridors_count++;
    return 1;
}

// a layout as one list of boxes, rooms then corridors (as chunks read its entities: fun/region.c)
static inline int dungeon_layout_boxes(const DungeonLayout* l, DungeonBox* boxes) {
    int count = 0;
    for (byte i = 0; i < l->rooms_count; i++) {
        boxes[count++] = l->rooms[i];
    }
    for (byte i = 0; i < l->corridors_count; i++) {
        boxes[count++] = l->corridors[i];
    }
    return count;
}

// the floor (its lowest air) for a dungeon under ground_low (the lowest ground over its zone): its tallest room,
//  its ceiling and rock over it, deeper by its seed, kept over bottom (the lowest block it may use)
static inline int dungeon_floor_level(uint seed, int ground_low, int bottom) {
    uint rng = seed_stream(seed, 2);
    const int depth = dungeon_room_height_max + 4 + seed_next_range(&rng, 0, 6);
    return int_max(ground_low - depth, bottom);
}
