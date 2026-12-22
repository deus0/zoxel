#define chunk2_depth 5
#define chunk2_length (1 << chunk2_depth)

static inline int chunk2_floor_divide(int tile) {
    return tile / chunk2_length - (tile % chunk2_length < 0);
}

int2 chunk2_world_to_chunk(int2 tile) {
    return (int2) { chunk2_floor_divide(tile.x), chunk2_floor_divide(tile.y) };
}

int2 chunk2_world_to_local(int2 tile) {
    const int2 chunk = chunk2_world_to_chunk(tile);
    return (int2) { tile.x - chunk.x * chunk2_length, tile.y - chunk.y * chunk2_length };
}

int2 chunk2_local_to_world(int2 chunk, int2 local) {
    return (int2) { chunk.x * chunk2_length + local.x, chunk.y * chunk2_length + local.y };
}

static byte chunk2_local_valid(int2 local) {
    return local.x >= 0 && local.x < chunk2_length && local.y >= 0 && local.y < chunk2_length;
}

static byte chunk2_position_valid(int2 position) {
    return position.x >= INT_MIN / chunk2_length && position.x <= INT_MAX / chunk2_length &&
        position.y >= INT_MIN / chunk2_length && position.y <= INT_MAX / chunk2_length;
}

entity find_chunk2(ecs* world, entity parent, int2 position) {
    if (!zox_valid(parent) || !zox_has(parent, Chunk2Parent)) {
        return 0;
    }
    iter children = zox_children(world, parent);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity child = children.entities[i];
            const Chunk2Position* cell = zox_get(child, Chunk2Position);
            if (cell && zox_has(child, Chunk2) && int2_equals(cell->value, position)) {
                zox_children_end(children);
                return child;
            }
        }
    }
    return 0;
}

entity chunk2_neighbor(ecs* world, entity chunk, int2 direction) {
    if (!zox_valid(chunk) || !zox_has(chunk, Chunk2) ||
        !((direction.x == 0 && (direction.y == -1 || direction.y == 1)) ||
          (direction.y == 0 && (direction.x == -1 || direction.x == 1)))) {
        return 0;
    }
    const int2 position = int2_add(zox_getv(chunk, Chunk2Position), direction);
    zox_each_link(world, chunk, Chunk2NeighborLink, neighbor) {
        if (int2_equals(zox_getv(neighbor, Chunk2Position), position)) {
            return neighbor;
        }
    }
    return 0;
}

byte chunk2_read_tile(ecs* world, entity chunk, int2 local) {
    if (!chunk2_local_valid(local) || !zox_valid(chunk) || !zox_has(chunk, Chunk2)) {
        return 0;
    }
    return getv_TileNode(zox_get(chunk, TileNode), chunk2_depth, (byte2) { local.x, local.y });
}

byte chunk2_write_tile(ecs* world, entity chunk, int2 local, byte index) {
    if (!chunk2_local_valid(local) || !zox_valid(chunk) || !zox_has(chunk, Chunk2)) {
        return 0;
    }
    TileNode* root = zox_getm(chunk, TileNode);
    const byte2 position = { local.x, local.y };
    if (getv_TileNode(root, chunk2_depth, position) == index) {
        return 1;
    }
    if (!set_TileNode(root, chunk2_depth, position, index)) {
        return 0;
    }
    zox_modified(chunk, TileNode);
    return 1;
}

void chunk2_reduce_tiles(ecs* world, entity chunk) {
    if (zox_valid(chunk) && zox_has(chunk, Chunk2)) {
        reduce_TileNode(zox_getm(chunk, TileNode));
    }
}

byte chunk2_read_world_tile(ecs* world, entity parent, int2 tile) {
    return chunk2_read_tile(world, find_chunk2(world, parent, chunk2_world_to_chunk(tile)), chunk2_world_to_local(tile));
}

byte chunk2_write_world_tile(ecs* world, entity parent, int2 tile, byte index) {
    return chunk2_write_tile(world, find_chunk2(world, parent, chunk2_world_to_chunk(tile)), chunk2_world_to_local(tile), index);
}
