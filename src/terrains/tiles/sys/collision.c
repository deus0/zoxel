// a 2D body's box against solid tiles, its frame's move swept an axis at a time from where it was (LastPosition2): x, then
//  y, so it slides along walls and floors, and a fast one can't pass through
//  - no tile there (off the terrain's chunks) is air
//  - moved further than its speed could, it was put there: no sweep

#define tile_skin 0.0005f        // an edge this close to a tile's side isn't in it
#define tile_ground_gap 0.01f    // stood on a tile this far under its feet

// the terrain a body's on, read once for a run of bodies on it
typedef struct {
    ecs* world;
    entity terrain;
    entity chunk;       // the last one read, the next tile's most often
    int2 chunk_position;
    float scale;
    byte solid[256];
} tile_ground;

static byte tile_ground_read(tile_ground* ground, ecs* world, entity terrain) {
    if (!zox_valid(terrain) || !zox_has(terrain, Chunk2Parent) || !zox_has(terrain, Scale1)) {
        return 0;
    }
    *ground = (tile_ground) { .world = world, .terrain = terrain, .scale = zox_getv(terrain, Scale1) };
    iter children = zox_children(world, zox_get_parent(world, terrain));
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity block = children.entities[i];
            if (zox_has(block, Block2)) {
                ground->solid[zox_getv(block, BlockIndex)] = zox_getv(block, BlockCollider) == zox_block_solid;
            }
        }
    }
    return ground->scale > 0;
}

static byte tile_solid(tile_ground* ground, int x, int y) {
    const int2 tile = { x, y };
    const int2 position = chunk2_world_to_chunk(tile);
    if (!ground->chunk || !int2_equals(position, ground->chunk_position)) {
        ground->chunk = find_chunk2(ground->world, ground->terrain, position);
        ground->chunk_position = position;
    }
    return ground->chunk && ground->solid[chunk2_read_tile(ground->world, ground->chunk, chunk2_world_to_local(tile))];
}

// a solid tile in a column (or row, across) of tiles, between two places along it
static byte tile_line_solid(tile_ground* ground, int line, float from, float to, byte across) {
    const int last = (int) floorf((to - tile_skin) / ground->scale);
    for (int i = (int) floorf((from + tile_skin) / ground->scale); i <= last; i++) {
        if (across ? tile_solid(ground, i, line) : tile_solid(ground, line, i)) {
            return 1;
        }
    }
    return 0;
}

// a box's middle moved along an axis (across: up and down, over the row's tiles), as far as the first solid tile
//  - other: its middle on the other axis
static float tile_sweep(tile_ground* ground, float from, float to, float half, float other, float other_half, byte across, byte* hit) {
    const float scale = ground->scale;
    *hit = 0;
    if (to > from) {
        const int last = (int) floorf((to + half - tile_skin) / scale);
        for (int line = (int) floorf((from + half - tile_skin) / scale) + 1; line <= last; line++) {
            if (tile_line_solid(ground, line, other - other_half, other + other_half, across)) {
                *hit = 1;
                return line * scale - half;
            }
        }
    } else if (to < from) {
        const int last = (int) floorf((to - half + tile_skin) / scale);
        for (int line = (int) floorf((from - half + tile_skin) / scale) - 1; line >= last; line--) {
            if (tile_line_solid(ground, line, other - other_half, other + other_half, across)) {
                *hit = 1;
                return (line + 1) * scale + half;
            }
        }
    }
    return to;
}

void tile_collision_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    init_delta_time();
    zox_sys_begin();
    zox_sys_in(Size2);
    zox_sys_out(LastPosition2);
    zox_sys_out(Position2);
    zox_sys_out(Velocity2D);
    zox_sys_out(Grounded);
    tile_ground ground = { 0 };
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Size2, size);
        zox_sys_o(LastPosition2, last);
        zox_sys_o(Position2, position);
        zox_sys_o(Velocity2D, velocity);
        zox_sys_o(Grounded, grounded);
        const entity terrain = zox_get_link(world, e, TerrainLink);
        if (!terrain || (terrain != ground.terrain && !tile_ground_read(&ground, world, terrain))) {
            ground.terrain = 0;
            continue;
        }
        const float2 half = { size->value.x / 2, size->value.y / 2 };
        const float2 from = last->value;
        float2 to = position->value;
        const float reach = ground.scale + 2 * (float) delta_time * (float_abs(velocity->value.x) + float_abs(velocity->value.y));
        byte hit_x = 0, hit_y = 0;
        if (float_abs(to.x - from.x) <= reach && float_abs(to.y - from.y) <= reach) {
            to.x = tile_sweep(&ground, from.x, to.x, half.x, from.y, half.y, 0, &hit_x);
            to.y = tile_sweep(&ground, from.y, to.y, half.y, to.x, half.x, 1, &hit_y);
        }
        if (hit_x) {
            velocity->value.x = 0;
        }
        if (hit_y) {
            velocity->value.y = 0;
        }
        // on the ground: not rising, a solid tile right under its feet
        const float feet = to.y - half.y;
        const int row = (int) floorf((feet - tile_ground_gap) / ground.scale);
        const byte stands = velocity->value.y <= 0 && feet - (row + 1) * ground.scale <= tile_ground_gap &&
            feet - (row + 1) * ground.scale >= -tile_skin && tile_line_solid(&ground, row, to.x - half.x, to.x + half.x, 1);
        grounded->value = stands ? ground_state_grounded : ground_state_air;
        position->value = to;
        last->value = to;
    }
    zox_sys_on_end();
} zoxd_system(tile_collision_system);
