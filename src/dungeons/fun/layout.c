// A dungeon's graph and its boxes, from its seed alone (dat/_.c): pure, no world, the same seed the same layout
//  - dungeon_layout: rooms in a grid over its zone, a tree of corridors grown from its entrance, then loops
//  - dungeon_layout_stairs: its exit, stairs from the entrance room up to the ground (the ground's heights asked of
//    the spawner); dungeon_layout_shaft, a shaft straight up, where no stairs fit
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
    room->wall = l->wall;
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
    corridor->wall = l->wall;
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

// its walls' thickness, from a stream of its own (salt 5)
static inline byte dungeon_wall_thickness(uint seed) {
    uint rng = seed_stream(seed, 5);
    return seed_next_range(&rng, dungeon_wall_min, dungeon_wall_max + 1);
}

// a dungeon in a zone (its middle, its size) with its floor at floor_y (the lowest air), no shaft yet
void dungeon_layout(DungeonLayout* l, uint seed, int2 center, byte2 zone, int floor_y) {
    l->rooms_count = 0;
    l->corridors_count = 0;
    l->chests_count = 0;
    l->exit_first = l->exit_count = l->exit_stairs = 0;
    memset(l->room_roles, 0, sizeof(l->room_roles));
    memset(l->room_monsters, 0, sizeof(l->room_monsters));
    l->wall = dungeon_wall_thickness(seed);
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
    l->corridors[l->corridors_count] = (DungeonBox) { { column.x, top, column.y }, { 2, surface_y + 2 - top, 2 }, l->wall };
    l->corridor_from[l->corridors_count] = 0;
    l->corridor_to[l->corridors_count] = dungeon_room_surface;
    l->exit_first = l->corridors_count++;
    l->exit_count = 1;
    l->exit_stairs = 0;
    return 1;
}

// the ground's height over a column (its top solid block), dungeon_no_surface where it's under water (no exit there)
typedef int (*dungeon_surface_fn)(const void* context, int2 column);

// a box clear of a layout's others: its inside never within a wall of theirs (skip: a room it may open, 255 none)
static inline byte dungeon_box_clear(const DungeonLayout* l, const DungeonBox* box, byte skip) {
    const int3 max = dungeon_box_max(box);
    const int grow = box->wall;
    for (byte i = 0; i < l->rooms_count + l->corridors_count; i++) {
        if (i == skip) {
            continue;
        }
        const DungeonBox* other = i < l->rooms_count ? &l->rooms[i] : &l->corridors[i - l->rooms_count];
        const int3 omax = dungeon_box_max(other);
        if (other->min.x - grow <= max.x && omax.x + grow >= box->min.x && other->min.y - grow <= max.y &&
            omax.y + grow >= box->min.y && other->min.z - grow <= max.z && omax.z + grow >= box->min.z) {
            return 0;
        }
    }
    return 1;
}

// the stairs out of the entrance room through its wall w (0 -x, 1 +x, 2 -z, 3 +z), across from block across: a
//  landing at its floor, then a step up a block each block on, till a step stands over the ground; into steps, 0 if
//  they don't fit (deeper than dungeon_stairs_max, under water, or within a wall of another box)
static inline byte dungeon_stairs_try(const DungeonLayout* l, byte w, int across, dungeon_surface_fn surface,
    const void* context, DungeonBox* steps)
{
    const DungeonBox* room = &l->rooms[0];
    const int3 max = dungeon_box_max(room);
    const byte along_x = w < 2;
    const int sign = w % 2 ? 1 : -1;
    const int edge = along_x ? (sign > 0 ? max.x : room->min.x) : (sign > 0 ? max.z : room->min.z);
    const int floor_y = room->min.y;
    for (int k = 0; k <= dungeon_stairs_max; k++) {
        const int along = edge + sign * (1 + k);
        DungeonBox* step = &steps[k];
        step->wall = l->wall;
        step->min.y = floor_y + k;
        step->size.y = dungeon_stair_height;
        if (along_x) {
            step->min = (int3) { along, step->min.y, across };
            step->size = (int3) { 1, step->size.y, dungeon_stair_width };
        } else {
            step->min = (int3) { across, step->min.y, along };
            step->size = (int3) { dungeon_stair_width, step->size.y, 1 };
        }
        if (!dungeon_box_clear(l, step, 0)) {
            return 0;
        }
        // its ground, the higher of its two columns
        int ground = INT_MIN;
        for (int c = 0; c < dungeon_stair_width; c++) {
            const int2 column = along_x ? (int2) { along, across + c } : (int2) { across + c, along };
            const int height = surface(context, column);
            if (height == dungeon_no_surface) {
                return 0;
            }
            ground = int_max(ground, height);
        }
        if (k > 0 && step->min.y > ground) {
            return k + 1;   // stood on the ground: out
        }
    }
    return 0;
}

// its exit: stairs from the entrance room's wall up to the ground, trying its walls in a seeded order (salt 6), at
//  three places along each, 1 if added (boxes clear of the rest, its steps corridors to dungeon_room_surface)
byte dungeon_layout_stairs(DungeonLayout* l, uint seed, dungeon_surface_fn surface, const void* context) {
    if (!l->rooms_count || !surface || l->corridors_count + dungeon_stairs_max + 1 > dungeon_corridors_max) {
        return 0;
    }
    uint rng = seed_stream(seed, 6);
    byte walls[4] = { 0, 1, 2, 3 };
    seed_next_shuffle(&rng, walls, 4);
    const DungeonBox* room = &l->rooms[0];
    DungeonBox steps[dungeon_stairs_max + 1];
    for (byte i = 0; i < 4; i++) {
        const byte w = walls[i];
        // across the wall, its corners kept: from a block in, to the far side less its width
        const int low = (w < 2 ? room->min.z : room->min.x) + 1;
        const int high = (w < 2 ? room->min.z + room->size.z : room->min.x + room->size.x) - 1 - dungeon_stair_width;
        if (low > high) {
            continue;
        }
        const int start = seed_next_range(&rng, low, high + 1);
        for (byte t = 0; t < 3; t++) {
            const int across = low + (start - low + t * (high - low + 1) / 3) % (high - low + 1);
            const int count = dungeon_stairs_try(l, w, across, surface, context, steps);
            if (!count) {
                continue;
            }
            l->exit_first = l->corridors_count;
            for (int k = 0; k < count; k++) {
                l->corridors[l->corridors_count] = steps[k];
                l->corridor_from[l->corridors_count] = 0;
                l->corridor_to[l->corridors_count] = dungeon_room_surface;
                l->corridors_count++;
            }
            l->exit_count = count;
            l->exit_stairs = 1;
            return 1;
        }
    }
    return 0;
}

// each room's corridors from the entrance (over corridors, not the shaft), 255 for none reached
static inline void dungeon_room_steps(const DungeonLayout* l, byte* steps) {
    memset(steps, 255, dungeon_rooms_max);
    if (!l->rooms_count) {
        return;
    }
    byte queue[dungeon_rooms_max];
    byte head = 0, tail = 0;
    steps[0] = 0;
    queue[tail++] = 0;
    while (head < tail) {
        const byte room = queue[head++];
        for (byte i = 0; i < l->corridors_count; i++) {
            const byte a = l->corridor_from[i], b = l->corridor_to[i];
            const byte other = a == room ? b : b == room ? a : 255;
            if (other != 255 && other != dungeon_room_surface && steps[other] == 255) {
                steps[other] = steps[room] + 1;
                queue[tail++] = other;
            }
        }
    }
}

static inline byte dungeon_box_has(const DungeonBox* box, int3 p) {
    const int3 max = dungeon_box_max(box);
    return p.x >= box->min.x && p.x <= max.x && p.y >= box->min.y && p.y <= max.y && p.z >= box->min.z && p.z <= max.z;
}

// a wall of a room (0 -x, 1 +x, 2 -z, 3 +z): the way a chest against it faces, into the room, and its direction (the
//  quarter turns taking +z there: block_direction_offset)
static const int2 dungeon_wall_facing[4] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
static const byte dungeon_wall_direction[4] = { 1, 3, 0, 2 };

// a chest against a room's wall, on its floor, facing in; its block and the one in front of it clear of every
//  corridor (a corridor's box reaches a block into the rooms it opens), 1 if one fits
static inline byte dungeon_place_chest(DungeonLayout* l, uint* rng, byte room) {
    const DungeonBox* box = &l->rooms[room];
    const int3 max = dungeon_box_max(box);
    byte walls[4] = { 0, 1, 2, 3 };
    seed_next_shuffle(rng, walls, 4);
    for (byte w = 0; w < 4; w++) {
        const byte wall = walls[w];
        const byte along_x = wall >= 2;
        // a seeded spot along it, then the rest of it in order, its corners left clear
        const int from = (along_x ? box->min.x : box->min.z) + 1, to = (along_x ? max.x : max.z) - 1;
        if (from > to) {
            continue;
        }
        const int start = seed_next_range(rng, from, to + 1);
        for (int k = 0; k <= to - from; k++) {
            const int along = from + (start - from + k) % (to - from + 1);
            const int3 at = along_x ?
                (int3) { along, box->min.y, wall == 2 ? box->min.z : max.z } :
                (int3) { wall == 0 ? box->min.x : max.x, box->min.y, along };
            const int3 front = { at.x + dungeon_wall_facing[wall].x, at.y, at.z + dungeon_wall_facing[wall].y };
            byte clear = 1;
            for (byte c = 0; c < l->corridors_count && clear; c++) {
                clear = !dungeon_box_has(&l->corridors[c], at) && !dungeon_box_has(&l->corridors[c], front);
            }
            for (byte c = 0; c < l->chests_count && clear; c++) {
                clear = !int3_equals(l->chests[c].at, at);
            }
            if (clear) {
                l->chests[l->chests_count++] = (DungeonChestSpot) { at, room, dungeon_wall_direction[wall] };
                return 1;
            }
        }
    }
    return 0;
}

// its rooms' roles, after its corridors and shaft (chests keep clear of them), from a stream of their own: the same
//  rooms and corridors whatever the roles; the entrance is safe, the farthest room from it holds treasure
void dungeon_layout_roles(DungeonLayout* l, uint seed) {
    uint rng = seed_stream(seed, 4);
    l->chests_count = 0;
    memset(l->room_roles, 0, sizeof(l->room_roles));
    memset(l->room_monsters, 0, sizeof(l->room_monsters));
    byte steps[dungeon_rooms_max];
    dungeon_room_steps(l, steps);
    byte farthest = 0;
    for (byte i = 1; i < l->rooms_count; i++) {
        if (steps[i] != 255 && (farthest == 0 || steps[i] > steps[farthest])) {
            farthest = i;
        }
    }
    for (byte i = 1; i < l->rooms_count; i++) {
        if (seed_next_chance(&rng, dungeon_monster_chance)) {
            const DungeonBox* room = &l->rooms[i];
            l->room_roles[i] |= dungeon_role_monsters;
            l->room_monsters[i] = int_min(1 + room->size.x * room->size.z / dungeon_monster_floor, dungeon_monsters_max);
        }
        if ((i == farthest || seed_next_chance(&rng, dungeon_treasure_chance)) && dungeon_place_chest(l, &rng, i)) {
            l->room_roles[i] |= dungeon_role_treasure;
        }
    }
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
//  its thickest ceiling and rock over it (its walls never break the ground), deeper by its seed, kept over bottom
//  (the lowest block it may use)
static inline int dungeon_floor_level(uint seed, int ground_low, int bottom) {
    uint rng = seed_stream(seed, 2);
    const int depth = dungeon_room_height_max + dungeon_wall_max + 3 + seed_next_range(&rng, 0, 6);
    return int_max(ground_low - depth, bottom);
}
