// tst: placement_preview, a block item's preview (actions/sys/placement_gizmo.c) shows only where placing would go in,
//  over the box it places: item_place's aim and multi_block_place's rules (item_place_fits)
//  - an all air chunk (air_chunk.c, no game, no player), a user looking straight down (its ray, RaycastAim), holding
//    a block or a bed, over:
//      - terrain: a block's preview a block on the aimed cell; a bed's two long, turned to the user's facing (+z)
//      - a blocked spot: a bed whose other half is in a block, hidden
//      - a bed needing ground: one of its bottom cells over air, hidden
//      - a model (a bed): not solid ground, hidden (never placed on)
//      - grass (a flower): never replaced nor placed on, hidden
//  - each once its ray and gizmo settle (states), then item_place: placed exactly when it was shown
//  - run: bash bsh/tst.sh placement_preview
typedef struct {
    const char* name;
    int3 at;            // the cell under the user, local to the chunk
    byte bed;           // holding a bed, else a block
    byte shown;         // 1 shown (and placed), 0 hidden
    float3 centre;      // its box, in blocks local to the chunk
    float3 half;
} ZoxTstPreview;

#define zox_tst_pprev_count 6
const ZoxTstPreview zox_tst_pprevs[zox_tst_pprev_count] = {
    { "a block on terrain", { 2, 4, 4 }, 0, 1, { 2.5f, 4.5f, 4.5f }, { 0.5f, 0.5f, 0.5f } },
    { "a bed on terrain", { 11, 4, 4 }, 1, 1, { 11.5f, 4.5f, 5.0f }, { 0.5f, 0.5f, 1 } },
    { "a bed into a block", { 5, 4, 4 }, 1, 0 },
    { "a bed half over air", { 8, 4, 4 }, 1, 0 },
    { "a block on a bed", { 2, 4, 10 }, 0, 0 },
    { "a block at grass", { 8, 4, 10 }, 0, 0 },
};
byte zox_tst_pprev_stage = 0;
byte zox_tst_pprev_index = 0;
byte zox_tst_pprev_settled = 0;
int zox_tst_pprev_frames = 0;
entity zox_tst_pprev_user = 0;
entity zox_tst_pprev_items[2];
int3 zox_tst_pprev_origin;              // the chunk's first block
int3 zox_tst_pprev_ray;                 // its ray's last cell, to see it settle
byte zox_tst_pprev_was_shown[zox_tst_pprev_count];
byte zox_tst_pprev_placed[zox_tst_pprev_count];
float3 zox_tst_pprev_box[zox_tst_pprev_count][2];

static inline int3 zox_tst_pprev_block(int x, int y, int z) {
    return int3_add(zox_tst_pprev_origin, (int3) { x, y, z });
}

// a voxel straight into its chunk's octree (ground, a block in the way): the ray and placing see it at once
static inline void zox_tst_pprev_set(ecs* world, entity terrain, int3 block, byte value) {
    byte3 local;
    const entity chunk = terrain_chunk_local(world, terrain, block, &local);
    if (!chunk) {
        return;
    }
    spinlock* lock = zox_octree_lock(world, chunk);
    zox_octree_lock_begin(lock);
    set_VoxelNode(zox_getm(chunk, VoxelNode), zox_getv(chunk, NodeDepth), local, value);
    zox_octree_lock_end(lock);
    zox_add(chunk, VoxelNodeDirty);
}

static inline entity zox_tst_pprev_item(ecs* world, entity block) {
    const entity e = zox_new();
    zox_set(e, Quantity, { 99 });
    zox_set_link(world, e, BlockLink, block);
    return e;
}

// the ground, the block in the way, a bed and grass to aim at, and the user holding a block
static inline void zox_tst_pprev_build(ecs* world, entity chunk, entity terrain, entity realm) {
    const int length = octree_size(zox_getv(chunk, NodeDepth));
    zox_tst_pprev_origin = int3_scale(zox_getv(chunk, ChunkPosition), length);
    const byte ground = zox_tst_ground_voxel(world, realm);
    const entity bed = zox_tst_fplace_block(world, realm, zox_id(BlockBed));
    const entity grass = zox_tst_fplace_block(world, realm, zox_id(BlockFlower));
    zox_tst_check(ground && zox_valid(bed) && zox_valid(grass), "the realm has no ground [%i], bed or flower block", ground);
    const int grounds[][3] = { { 2, 3, 4 }, { 11, 3, 4 }, { 11, 3, 5 }, { 5, 3, 4 }, { 5, 3, 5 }, { 8, 3, 4 }, { 8, 3, 10 },
        { 5, 4, 5 } };  // the last in the bed's way
    for (byte i = 0; i < 8; i++) {
        zox_tst_pprev_set(world, terrain, zox_tst_pprev_block(grounds[i][0], grounds[i][1], grounds[i][2]), ground);
    }
    zox_tst_check(zox_tst_place_supported(world, terrain, realm, zox_tst_pprev_block(2, 4, 10), zox_getv(bed, BlockIndex), 0),
        "the bed to aim at wasn't placed");
    zox_set_link(world, grass, ModelLink, spawn_model_grass(world, 666, block_model_depth(), color_green));
    VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
    a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = zox_getv(grass, BlockIndex), .position = { 8, 4, 10 } });
    zox_tst_pprev_items[0] = zox_tst_pprev_item(world, realm_voxel_block(world, realm, ground));
    zox_tst_pprev_items[1] = zox_tst_pprev_item(world, bed);
    const entity user = zox_new();
    zox_add(user, Character);
    zox_add(user, GizmoOwner);
    zox_set(user, RaycastRange, { 8 * zox_getv(terrain, BlockScale) });
    zox_add(user, RaycastVoxelData);
    zox_set(user, RaycastType, { zox_raycast_type_place });
    zox_set(user, ActiveAction, { zox_tst_pprev_items[0] });
    zox_set(user, Rotation3D, { quaternion_identity });   // facing +z
    zox_set(user, Position3D, { float3_zero });
    zox_set(user, RaycastAim, { float3_down });
    zox_set_link(world, user, TerrainLink, terrain);
    zox_tst_pprev_user = user;
}

// the user over a cell, looking straight down, holding its item
static inline void zox_tst_pprev_aim(ecs* world, const ZoxTstPreview* p, float scale) {
    const int3 b = zox_tst_pprev_block(p->at.x, p->at.y, p->at.z);
    const float3 middle = { (b.x + 0.5f) * scale, 0, (b.z + 0.5f) * scale };
    zox_setv(zox_tst_pprev_user, Position3D, ((float3) { middle.x, (b.y + 2.5f) * scale, middle.z }));
    zox_setv(zox_tst_pprev_user, RaycastAim, ((float3) { middle.x, (b.y - 2) * scale, middle.z }));
    zox_setv(zox_tst_pprev_user, ActiveAction, zox_tst_pprev_items[p->bed]);
}

// its gizmo's box, in blocks local to the chunk; 0 if it's hidden
static inline byte zox_tst_pprev_gizmo(ecs* world, float scale, float3* centre, float3* half) {
    const entity gizmo = zox_get_link(world, zox_tst_pprev_user, Gizmo);
    if (!zox_valid(gizmo)) {
        return 0;
    }
    const float3 p = zox_getv(gizmo, Position3D);
    *centre = float3_sub(float3_scale(p, 1 / scale), int3_to_float3(zox_tst_pprev_origin));
    *half = float3_scale(zox_getv(gizmo, Bounds3D), 1 / scale);
    return !float3_equals(p, raycast_gizmo_hidden);
}

byte zox_tst_placement_preview_ready(ecs* world) {
    const entity chunk = zox_tst_air_chunk(world);
    if (!chunk) {
        return 0;
    }
    const entity terrain = zox_tst_world_terrain;
    const float scale = zox_getv(terrain, BlockScale);
    zox_tst_pprev_frames++;
    zox_tst_progress(zox_tst_pprev_stage * 1000 + zox_tst_pprev_index * 100 + zox_tst_pprev_frames);
    if (zox_tst_pprev_frames > 600) {
        return 1;   // the checks say which didn't
    }
    if (zox_tst_pprev_stage == 0) {
        zox_tst_pprev_build(world, chunk, terrain, zox_tst_world_realm);
        zox_tst_pprev_stage = 1;
        return 0;
    }
    if (zox_tst_pprev_stage == 1) {
        zox_tst_waiting = "the bed and grass to aim at, their models";
        const byte3 models[2] = { { 2, 4, 10 }, { 8, 4, 10 } };
        for (byte i = 0; i < 2; i++) {
            const entity vode = zox_tst_fplace_vode(world, chunk, models[i]);
            const entity mesh = zox_valid(vode) ? zox_get_link(world, vode, InstanceLink) : 0;
            if (!zox_valid(mesh) || !zox_has(mesh, MeshVertices) || !zox_get(mesh, MeshVertices)->length) {
                return 0;
            }
        }
        zox_tst_pprev_aim(world, &zox_tst_pprevs[0], scale);
        zox_tst_pprev_stage = 2;
        zox_tst_pprev_frames = 0;
        return 0;
    }
    // each aim: its ray the same a few frames running (the gizmo drawn from it), then placed
    const ZoxTstPreview* p = &zox_tst_pprevs[zox_tst_pprev_index];
    zox_tst_waiting = p->name;
    const RaycastVoxelData* ray = zox_get(zox_tst_pprev_user, RaycastVoxelData);
    const entity gizmo = zox_get_link(world, zox_tst_pprev_user, Gizmo);
    const byte same = ray->result != rayhit_none && int3_equals(ray->positionv_last, zox_tst_pprev_ray);
    zox_tst_pprev_ray = ray->positionv_last;
    zox_tst_pprev_settled = same ? zox_tst_pprev_settled + 1 : 0;
    if (zox_tst_pprev_settled < 3 || !zox_valid(gizmo)) {
        return 0;
    }
    const byte i = zox_tst_pprev_index;
    zox_tst_pprev_was_shown[i] = zox_tst_pprev_gizmo(world, scale, &zox_tst_pprev_box[i][0], &zox_tst_pprev_box[i][1]);
    const entity item = zox_tst_pprev_items[p->bed];
    const byte before = zox_getv(item, Quantity);
    item_place(world, item, zox_tst_pprev_user);
    zox_tst_pprev_placed[i] = zox_getv(item, Quantity) != before;
    zox_tst_pprev_index++;
    zox_tst_pprev_settled = 0;
    zox_tst_pprev_frames = 0;
    if (zox_tst_pprev_index == zox_tst_pprev_count) {
        return 1;
    }
    zox_tst_pprev_aim(world, &zox_tst_pprevs[zox_tst_pprev_index], scale);
    return 0;
}

void zox_tst_placement_preview_check(ecs* world) {
    zox_tst_check(zox_tst_pprev_index == zox_tst_pprev_count, "only [%i] of [%i] aims settled (stage [%i])", zox_tst_pprev_index,
        zox_tst_pprev_count, zox_tst_pprev_stage);
    for (byte i = 0; i < zox_tst_pprev_index; i++) {
        const ZoxTstPreview* p = &zox_tst_pprevs[i];
        const float3 c = zox_tst_pprev_box[i][0], h = zox_tst_pprev_box[i][1];
        const byte shown = zox_tst_pprev_was_shown[i];
        zox_log("[tst] [%s] shown [%i] placed [%i], box [%.2f %.2f %.2f] half [%.2f %.2f %.2f]", p->name, shown,
            zox_tst_pprev_placed[i], c.x, c.y, c.z, h.x, h.y, h.z);
        zox_tst_check(shown == zox_tst_pprev_placed[i], "[%s] shown [%i] but placed [%i]", p->name, shown, zox_tst_pprev_placed[i]);
        zox_tst_check(shown == p->shown, "[%s] shown [%i], not [%i]", p->name, shown, p->shown);
        if (shown) {
            zox_tst_check(float3_distance(c, p->centre) < 0.01f && float3_distance(h, p->half) < 0.01f,
                "[%s] its box [%.2f %.2f %.2f] half [%.2f %.2f %.2f], not [%.2f %.2f %.2f] half [%.2f %.2f %.2f]", p->name,
                c.x, c.y, c.z, h.x, h.y, h.z, p->centre.x, p->centre.y, p->centre.z, p->half.x, p->half.y, p->half.z);
        }
    }
    // grass is never replaced
    const entity grass = zox_tst_fplace_block(world, zox_tst_world_realm, zox_id(BlockFlower));
    const int at = terrain_voxel_at(world, zox_tst_world_terrain, zox_tst_pprev_block(8, 4, 10));
    zox_tst_check(zox_valid(grass) && at == zox_getv(grass, BlockIndex), "the grass's voxel is [%i]", at);
}

void zox_tsts_placement_preview(ecs* world) {
    zox_tst_add("placement_preview", zox_tst_placement_preview_ready, zox_tst_placement_preview_check, 60);
    zox_tst_set_setup("placement_preview", NULL, 1);
    zox_tst_set_full("placement_preview");    // the realm's bed and flower models (models): the full app, until fixture blocks
}
