// What a portal stands on
//  - a surface: every block right behind its quad solid, and to open one there, every one right in front open
#define portal_surface_none 0
#define portal_surface_solid 1
#define portal_surface_unknown 2    // its blocks aren't loaded, or drawn coarser far away

// a terrain's cells as a body meets them, 0 if it has none
static byte portal_ground(ecs* world, entity terrain, byte cells[256], collider_grid3* grid) {
    const entity realm = zox_get_link(world, terrain, RealmLink);
    if (!zox_has(terrain, ChunkLinks) || !zox_valid(realm) || !zox_has(realm, BlockLinks)) {
        return 0;
    }
    voxel_ground_cells(world, zox_get(realm, BlockLinks), cells);
    *grid = voxel_ground(world, terrain, cells);
    return grid->scale > 0;
}

// it holds the trees round a box: how many
static int portal_ground_hold(collider_grid3* grid, const obb* box) {
    const float3 bounds = obb_bounds(box);
    return collider_grid3_hold(grid, collider_grid3_cell(grid, float3_sub(box->centre, bounds)),
        collider_grid3_cell(grid, float3_add(box->centre, bounds)), 0);
}

// has a chunk its blocks: made, not waiting to be (just spawned, it isn't Generating yet) and not coarser, far away
static byte portal_chunk_whole(ecs* world, entity chunk, byte depth) {
    if (!zox_valid(chunk) || !zox_has(chunk, VoxelNode) || zox_has(chunk, Generating) || zox_getv(chunk, NodeDepth) < depth) {
        return 0;
    }
    const byte dirty = zox_has(chunk, ChunkLodDirty) ? zox_getv(chunk, ChunkLodDirty) : zox_chunk_lod_dirty_end;
    return dirty != zox_chunk_lod_dirty_generate && dirty != zox_chunk_lod_dirty_generating;
}

// are the chunks it holds all there
static byte portal_ground_whole(ecs* world, const ChunkLinks* chunks, const collider_grid3* grid, int held) {
    for (int i = 0; i < held; i++) {
        const int3 at = { grid->from.x + i % grid->size.x, grid->from.y + i / grid->size.x % grid->size.y, grid->from.z + i / (grid->size.x * grid->size.y) };
        const entity chunk = int3_hashmap_get(chunks->value, at);
        if (!portal_chunk_whole(world, chunk, grid->depth)) {
            return 0;
        }
    }
    return 1;
}

static byte portal_on_surface(collider_grid3* grid, const quad3* q, byte clear) {
    const float side = grid->scale * 0.5f;      // into the cells either side
    const float2 half = { q->half.x - side * 0.05f, q->half.y - side * 0.05f };
    const int across = ceilf(half.x * 2 / side), up = ceilf(half.y * 2 / side);
    for (int y = 0; y <= up; y++) {
        for (int x = 0; x <= across; x++) {
            float3 p = { half.x * (2.0f * x / across - 1), half.y * (2.0f * y / up - 1), -side };
            if (!collider_grid3_solid(grid, collider_grid3_cell(grid, quad3_world(q, p)))) {
                return 0;
            }
            p.z = side;
            if (clear && collider_grid3_solid(grid, collider_grid3_cell(grid, quad3_world(q, p)))) {
                return 0;
            }
        }
    }
    return 1;
}

// is what a portal's quad is on still there (portal_surface_*)
byte portal_surface(ecs* world, entity terrain, const quad3* q) {
    byte cells[256];
    collider_grid3 grid;
    if (!portal_ground(world, terrain, cells, &grid)) {
        return portal_surface_unknown;
    }
    const ChunkLinks* chunks = zox_get(terrain, ChunkLinks);
    const obb box = obb_new(q->position, q->rotation, (float3) { q->half.x, q->half.y, grid.scale });
    const int held = portal_ground_hold(&grid, &box);
    if (!portal_ground_whole(world, chunks, &grid, held)) {
        return portal_surface_unknown;
    }
    collider_tree3 trees[held];
    spinlock* locks[held];
    const int locked = voxel_ground_trees(world, chunks, &grid, trees, locks);
    const byte on = portal_on_surface(&grid, q, 0);
    zox_octree_locks_read_end(locks, locked);
    return on ? portal_surface_solid : portal_surface_none;
}

// does a quad overlap a portal in its world, but for one
static byte portal_overlaps(ecs* world, entity terrain, const quad3* q, entity except) {
    const float thick = 0.1f;
    const float side = 0.01f;     // two side by side don't
    const obb box = obb_new(q->position, q->rotation, (float3) { q->half.x - side, q->half.y - side, thick });
    byte overlaps = 0;
    zox_each_begin(Portal);
        if (overlaps || e == except || zox_get_link(world, e, TerrainLink) != terrain) {
            continue;
        }
        const quad3 other = portal_quad(world, e);
        const obb box2 = obb_new(other.position, other.rotation, (float3) { other.half.x, other.half.y, thick });
        float3 normal;
        float depth;
        overlaps = obb_contact(&box, &box2, &normal, &depth);
    zox_each_end();
    return overlaps;
}

// finds a portal room on the surface it's put on: where it is, else the nearest place along it, up to half its size away
//  - `step` metres at a time, at least a block away
//  - all of it on solid blocks (a chunk that isn't there has none), nothing in front of it, over no other portal (`except` aside: the one it replaces)
//  - 0 without any, the quad as it was
byte portal_surface_fit(ecs* world, entity terrain, quad3* q, float step, entity except) {
    byte cells[256];
    collider_grid3 grid;
    if (!zox_valid(terrain) || !portal_ground(world, terrain, cells, &grid)) {
        return 0;
    }
    const ChunkLinks* chunks = zox_get(terrain, ChunkLinks);
    const float2 away_most = { float_max(q->half.x, grid.scale), float_max(q->half.y, grid.scale) };
    const obb box = obb_new(q->position, q->rotation, (float3) { q->half.x + away_most.x, q->half.y + away_most.y, grid.scale });
    const int held = portal_ground_hold(&grid, &box);
    collider_tree3 trees[held];
    spinlock* locks[held];
    const int locked = voxel_ground_trees(world, chunks, &grid, trees, locks);
    const int across = away_most.x / step + 0.01f, up = away_most.y / step + 0.01f;
    float nearest = FLT_MAX;
    quad3 best = *q;
    for (int y = -up; y <= up; y++) {
        for (int x = -across; x <= across; x++) {
            const float away = hypotf(x, y);
            quad3 at = *q;
            at.position = quad3_world(q, (float3) { x * step, y * step, 0 });
            if (away < nearest && portal_on_surface(&grid, &at, 1) && !portal_overlaps(world, terrain, &at, except)) {
                nearest = away;
                best = at;
            }
        }
    }
    zox_octree_locks_read_end(locks, locked);
    *q = best;
    return nearest < FLT_MAX;
}
