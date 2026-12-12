// tst: lod_border_light, a wall's faces beside a coarser chunk are no brighter than the air in front of them, as the
//  light helpers read it (light_helpers.c zox_tst_light_at, zox_tst_face_light_bound): game test town_light's
//  "faces round homes brighter than the light in front of them" was that air read at the coarse chunk's own depth with
//  a full detail position, another cell of its tree; the meshes were right
//  - data by hand, no world: the chunk3 parent fixture's top layer, its x -1 chunks a depth coarser
//  - a wall at x 0 (chunk 0 1 0's first layer) facing x -1's air; that air's sky lit by hand: dark below its middle,
//    sunlight above, its wall's meshes relit
//  - each wall face's corners against the 3 x 3 air in front: none over it, sky's; those well inside the sunlit half
//    (not by its edges) in full sunlight: the coarse chunk's light was read
//  - cpu meshing (its setup): its mesh colours on the cpu to read
//  - run: bash bsh/tst.sh lod_border_light
byte zox_tst_lbl_stage = 0;
int zox_tst_lbl_faces = 0;
int zox_tst_lbl_over = 0;
int zox_tst_lbl_under = 0;     // faces well inside the sunlit air drawn darker (the coarse chunk's light not read)

static byte zox_tst_lbl_depth(int3 position) {
    return position.x == -1 ? terrain_depth - 1 : terrain_depth;
}

void zox_tst_lod_border_light_setup() {
    zox_tst_chunks_depth = zox_tst_lbl_depth;
    zox_tst_chunks_y_min = 1;
    zox_chunks3_gpu_meshing = 0;
}

// the coarse chunk's sky lit by hand: dark under its middle, sunlight over it
static inline void zox_tst_lbl_light(ecs* world, entity chunk) {
    const byte depth = zox_getv(chunk, NodeDepth);
    const int length = octree_size(depth);
    LightOctree* lights = zox_getm(chunk, LightOctree);
    spinlock* lock = &zox_getm(chunk, LightLock)->value;
    spin_lock(lock);
    for (byte x = 0; x < length; x++) for (byte y = 0; y < length; y++) for (byte z = 0; z < length; z++) {
        set_LightOctree(lights, depth, (byte3) { x, y, z }, y < length / 2 ? darklight : sunlight);
    }
    spin_unlock(lock);
}

static inline void zox_tst_lbl_relight(ecs* world, entity chunk) {
    entity meshes[zox_chunk_meshes_max];
    const uint count = get_chunk_meshes(world, chunk, meshes);
    for (uint i = 0; i < count; i++) {
        zox_add(meshes[i], BuildMeshColors);
    }
}

byte zox_tst_lod_border_light_ready(ecs* world) {
    const entity parent = zox_tst_chunk3_parent_ready(world);
    if (!parent) {
        return 0;
    }
    zox_tst_progress(zox_tst_lbl_stage);
    const entity wall = zox_tst_chunk_at(world, (int3) { 0, 1, 0 });
    if (zox_tst_lbl_stage == 0) {
        const byte solid = zox_tst_chunks_block(world, zox_block_material_solid, 0);
        zox_tst_check(solid, "the realm has no solid block");
        if (!solid) {
            return 1;
        }
        const int length = octree_size(terrain_depth);
        for (byte y = 0; y < length; y++) for (byte z = 0; z < length; z++) {
            zox_tst_room_set(world, wall, (byte3) { 0, y, z }, solid, 0);
        }
        zox_tst_lbl_stage = 1;
        return 0;
    }
    if (zox_tst_lbl_stage == 1) {
        zox_tst_lbl_light(world, zox_tst_chunk_at(world, (int3) { -1, 1, 0 }));
        zox_tst_lbl_relight(world, wall);
        zox_tst_lbl_stage = 2;
        return 0;
    }
    return 1;
}

// a face of the wall facing x -1 (its plane at x 0): its corners against the air in front
static void zox_tst_lbl_face(ecs* world, entity terrain, const zox_tst_mesh_face* face, void* data) {
    (void) data;
    int3 cell, front;
    if (zox_tst_mesh_face_cells(face, &cell, &front) != 0 || cell.x != 0) {
        return;
    }
    zox_tst_lbl_faces++;
    const int length = octree_size(terrain_depth);
    const int y = front.y - length;
    zox_tst_lbl_under += y > length / 2 && y < length - 1 && front.z > 0 && front.z < length - 1 &&
        face->sky_least < sunlight;
    const byte bound = zox_tst_face_light_bound(world, terrain, front, 0, zox_light_sky);
    if (face->sky > bound + 1) {
        if (!zox_tst_lbl_over) {
            zox_log("[tst] lod_border_light: a face in front of [%i %i %i]: sky [%i] over its air's [%i]", front.x,
                front.y, front.z, face->sky, bound);
        }
        zox_tst_lbl_over++;
    }
}

void zox_tst_lod_border_light_check(ecs* world) {
    const entity wall = zox_tst_chunk_at(world, (int3) { 0, 1, 0 });
    zox_tst_chunk_mesh_faces(world, zox_tst_chunks_parent, wall, zox_tst_lbl_face, NULL);
    // the hand lit air kept its light (nothing flooded over it): sunlight over its middle, dark under it
    const int length = octree_size(terrain_depth);
    const byte high = zox_tst_light_at(world, zox_tst_chunks_parent, (int3) { -1, length + length - 1, 4 }, zox_light_sky);
    const byte low = zox_tst_light_at(world, zox_tst_chunks_parent, (int3) { -1, length, 4 }, zox_light_sky);
    zox_log("[tst] [metric] lod_border_light: [%i] wall faces, [%i] brighter than their air, [%i] darker in sunlit air; "
        "the air sky [%i] high [%i] low", zox_tst_lbl_faces, zox_tst_lbl_over, zox_tst_lbl_under, high, low);
    zox_tst_check(high == sunlight && low == darklight, "the hand lit air changed: sky [%i] high [%i] low", high, low);
    zox_tst_check(zox_tst_lbl_faces == length * length, "[%i] wall faces facing the coarse chunk, not [%i]",
        zox_tst_lbl_faces, length * length);
    zox_tst_check(!zox_tst_lbl_under, "[%i] wall faces in sunlit air darker than it", zox_tst_lbl_under);
    zox_tst_check(!zox_tst_lbl_over, "[%i] wall faces brighter than the air in front of them", zox_tst_lbl_over);
}
