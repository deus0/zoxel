// the clothes' skin (tst clothes): each piece's vertices move with only the parts under it, in every pose
//  - a piece's parts: its slot's parent part, and that part's ancestors and descendants whose box meets the piece's (a
//      shoe's rim the calf's, the shorts' waist the chest's); never a part only beside it (an arm by the shorts)
//  - weights: a vertex's weighted bones are its piece's parts', or blended at a joint with one (a collar with the neck)
//  - posed (body_poses' poses, the bones turned about their pivots on the cpu as bone.vert moves vertices): each vertex
//      on one bone keeps its distance to one of its parts (to the nearest point of its box, PartPosition and PartSize:
//      the body under a shirt is all shirt) within a voxel and a half, and no edge between vertices of bones not joined
//      stretches past that (a vertex on a wrong bone flies off with it); blended ones fold at a joint as the skin does
#define zox_tst_skin_tolerance 1.5f // voxels

// a slot is the other or under it
static inline byte zox_tst_skin_under(ecs* world, entity slot, entity other) {
    for (; zox_valid(slot); slot = zox_get_parent(world, slot)) {
        if (slot == other) {
            return 1;
        }
    }
    return 0;
}

// a part's slot under the clothes' slot (tst comment above)
static inline byte zox_tst_skin_covers(ecs* world, entity cloth, entity slot) {
    const entity parent = zox_get_parent(world, cloth);
    if (!zox_valid(slot) || zox_getv(slot, SlotAnchor) == body_anchor_over || !zox_valid(zox_get_link(world, slot, DataLink)) ||
        (!zox_tst_skin_under(world, slot, parent) && !zox_tst_skin_under(world, parent, slot))) {
        return 0;
    }
    const byte3 p = zox_getv(cloth, PartPosition), s = zox_getv(cloth, PartSize);
    const byte3 q = zox_getv(slot, PartPosition), t = zox_getv(slot, PartSize);
    return slot == parent || (p.x < q.x + t.x && q.x < p.x + s.x && p.y < q.y + t.y && q.y < p.y + s.y &&
        p.z < q.z + t.z && q.z < p.z + s.z);
}

// each bone posed: turned by its role's euler (body_poses' poses) about its pivot (BonePosition), its parent's first
typedef struct {
    float4 rotation[zox_bones_max];
    float3 position[zox_bones_max];
    float3 pivot[zox_bones_max];
    byte parents[256];
    byte done[zox_bones_max];
    const zox_tst_pose* pose;
    const BoneLinks* bones;
} zox_tst_skin_pose;

static void zox_tst_skin_bone(zox_tst_skin_pose* s, byte i) {
    if (s->done[i]) {
        return;
    }
    s->done[i] = 1;
    byte role = zox_pose_none;
    for (int k = 0; k < zox_tst_poses_bones_length; k++) {
        role = zox_tst_poses_bones[k] == s->bones->value[i] ? zox_tst_poses_roles[k] : role;
    }
    const float4 local = quaternion_from_euler(float3_scale(s->pose->rotations[role], degrees_to_radians));
    const byte p = s->parents[i];
    if (p >= s->bones->length || p == i) {
        s->rotation[i] = local;
        s->position[i] = s->pivot[i];
        return;
    }
    zox_tst_skin_bone(s, p);
    s->rotation[i] = quaternion_multiply(s->rotation[p], local);
    s->position[i] = float3_add(s->position[p], quaternion_rotate_vector(s->rotation[p], float3_sub(s->pivot[i], s->pivot[p])));
}

static inline float3 zox_tst_skin_move(const zox_tst_skin_pose* s, byte bone, float3 v) {
    return float3_add(s->position[bone], quaternion_rotate_vector(s->rotation[bone], float3_sub(v, s->pivot[bone])));
}

// a vertex's bone (its weight) is one of its piece's parts', or blended at a joint with one (a collar with the neck)
static inline byte zox_tst_skin_bone_ok(const byte* allowed, const byte* parents, byte bone, int weight, byte other) {
    return !weight || allowed[bone] || (allowed[other] && (parents[bone] == other || parents[other] == bone));
}

// two vertices share a bone, or a joint (an edge between them can stretch only as the skin at a joint does)
static inline byte zox_tst_skin_joined(const byte* parents, byte4 a, byte4 b) {
    const byte as[2] = { a.z < 255 ? a.x : a.y, a.z ? a.y : a.x }, bs[2] = { b.z < 255 ? b.x : b.y, b.z ? b.y : b.x };
    for (int i = 0; i < 2; i++)
    for (int j = 0; j < 2; j++) {
        if (as[i] == bs[j] || parents[as[i]] == bs[j] || parents[bs[j]] == as[i]) {
            return 1;
        }
    }
    return 0;
}

// a vertex as bone.vert moves it: its two bones blended by its weight
static inline float3 zox_tst_skin_vertex_move(const zox_tst_skin_pose* s, float3 v, byte4 w) {
    const float t = w.z / 255.0f;
    return float3_add(float3_scale(zox_tst_skin_move(s, w.x, v), 1 - t), float3_scale(zox_tst_skin_move(s, w.y, v), t));
}

// the player's clothes' vertices checked at rest and in each pose; name says which build (its arms)
void zox_tst_clothes_skin(ecs* world, entity character, const zox_tst_cloth* clothes, int count, const char* name) {
    const entity skeleton = get_skeleton(world, character);
    const entity mesh = zox_get_link(world, skeleton, ActiveMesh);
    const entity body = zox_get_link(world, character, VoxLink);
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    zox_tst_check(bones->length && bones->length <= zox_bones_max, "[%s] [%i] bones, the shader holds [%i]", name,
        bones->length, zox_bones_max);
    if (!bones->length || bones->length > zox_bones_max) {
        return;
    }
    zox_tst_poses_find(world, skeleton);
    // each piece's parts' bones
    byte allowed[zox_tst_clothes_max][zox_bones_max] = { 0 };
    for (int b = 0; b < bones->length; b++) {
        const entity slot = zox_valid(bones->value[b]) ? zox_getv(bones->value[b], BoneSlot) : 0;
        for (int i = 0; i < count; i++) {
            allowed[i][b] = zox_tst_skin_covers(world, clothes[i].slot, slot);
        }
    }
    MeshIndicies indicies = { 0 };
    MeshVertices vertices = { 0 };
    BoneIndexes weights = { 0 };
    zox_tst_poses_mesh(world, mesh, &indicies, &vertices, &weights);
    const int length = int_min(vertices.length, weights.length) / 4 * 4;
    // the body's voxels at its depth: a face's voxel is behind its middle
    const byte depth = zox_getv(body, NodeDepth);
    const float scale = zox_getv(body, BlockScale);
    const float voxel = scale * (1 << (depth - int_min(depth, zox_getv(mesh, RenderDepth))));
    const float3 bounds = calculate_vox_bounds(zox_getv(body, ChunkSize), scale);
    const VoxelNode* voxels = zox_get(body, VoxelNode);
    const ColorRGBs* colors = zox_get(body, ColorRGBs);
    const byte3 size = zox_getv(character, BodySize);
    // each voxel's piece (its colour's, in its box) + 1, 0 the body's
    byte* pieces = calloc((size_t) size.x * size.y * size.z, 1);
    for (int x = 0; x < size.x; x++)
    for (int y = 0; y < size.y; y++)
    for (int z = 0; z < size.z; z++) {
        const byte v = getv_VoxelNode(voxels, depth, (byte3) { x, y, z });
        for (int i = 0; v && i < count && zox_valid(clothes[i].model); i++) {
            const byte3 p = zox_getv(clothes[i].slot, PartPosition), s = zox_getv(clothes[i].slot, PartSize);
            const ColorRGBs* own = zox_get(clothes[i].model, ColorRGBs);
            byte coloured = 0;
            for (int j = 0; j < own->length; j++) {
                coloured |= color_rgb_equals(own->value[j], colors->value[v - 1]);
            }
            if (coloured && x >= p.x && y >= p.y && z >= p.z && x < p.x + s.x && y < p.y + s.y && z < p.z + s.z) {
                pieces[(x * size.y + y) * size.z + z] = i + 1;
                break;
            }
        }
    }
    zox_tst_skin_pose* s = calloc(1, sizeof(zox_tst_skin_pose));
    s->bones = bones;
    memset(s->parents, 255, sizeof(s->parents));
    bone_parents_fill(world, bones, s->parents);
    // the clothes' vertices: their piece, and their bones are its parts' (or a joint's blend with one)
    byte* skin = calloc(length ? length : 1, 1);
    int clothes_vertices = 0, wrong_bones = 0;
    for (int f = 0; f < length / 4; f++) {
        const float3* v = &vertices.value[f * 4];
        const int* face = &indicies.value[f * 6];
        const float3 c = float3_scale(float3_add(float3_add(v[0], v[1]), float3_add(v[2], v[3])), 0.25f);
        const float3 n = float3_normalize(float3_cross(float3_sub(v[face[1] - f * 4], v[face[0] - f * 4]),
            float3_sub(v[face[2] - f * 4], v[face[0] - f * 4])));
        int piece = 0;
        for (int side = 0; side < 2 && !piece; side++) {
            const float3 at = float3_add(c, float3_scale(n, (side ? 0.5f : -0.5f) * scale));
            const int3 g = { (int) floorf((at.x + bounds.x) / scale), (int) floorf((at.y + bounds.y) / scale),
                (int) floorf((at.z + bounds.z) / scale) };
            if (g.x >= 0 && g.y >= 0 && g.z >= 0 && g.x < size.x && g.y < size.y && g.z < size.z &&
                getv_VoxelNode(voxels, depth, int3_to_byte3(g))) {
                piece = pieces[(g.x * size.y + g.y) * size.z + g.z];
                break;
            }
        }
        for (int k = 0; k < 4; k++) {
            skin[f * 4 + k] = piece;
            if (!piece) {
                continue;
            }
            clothes_vertices++;
            const byte4 w = weights.value[f * 4 + k];
            const byte wrong = w.x >= bones->length || w.y >= bones->length ||
                !zox_tst_skin_bone_ok(allowed[piece - 1], s->parents, w.x, 255 - w.z, w.y) ||
                !zox_tst_skin_bone_ok(allowed[piece - 1], s->parents, w.y, w.z, w.x);
            if (wrong && wrong_bones++ < 6) {
                zox_log("[tst]   [%s] [%s] vertex [%.3f %.3f %.3f] on bones [%s %i] [%s %i] weight [%i]", name,
                    zox_get_name(clothes[piece - 1].item), v[k].x, v[k].y, v[k].z,
                    zox_tst_poses_role_of(bones->value[w.x < bones->length ? w.x : 0]), w.x,
                    zox_tst_poses_role_of(bones->value[w.y < bones->length ? w.y : 0]), w.y, w.z);
            }
        }
    }
    zox_log("[tst] [%s] skin: body [%ix%ix%i], [%i] clothes vertices, [%i] on a part they don't cover", name, size.x, size.y,
        size.z, clothes_vertices, wrong_bones);
    zox_tst_check(clothes_vertices && !wrong_bones, "[%s] [%i] of [%i] clothes vertices weighted to a part they don't cover",
        name, wrong_bones, clothes_vertices);
    // each pose: a vertex keeps its distance to one of its parts, its faces' edges don't stretch
    for (int b = 0; b < bones->length; b++) {
        s->pivot[b] = zox_getv(bones->value[b], BonePosition);
    }
    float3* posed = malloc(sizeof(float3) * (length ? length : 1));
    for (int p = 0; p < zox_tst_poses_count; p++) {
        s->pose = &zox_tst_poses[p];
        memset(s->done, 0, sizeof(s->done));
        for (int b = 0; b < bones->length; b++) {
            zox_tst_skin_bone(s, b);
        }
        int drifted = 0, stretched = 0;
        float worst = 0, longest = 0;
        for (int i = 0; i < length; i++) {
            const int piece = skin[i];
            if (!piece) {
                continue;
            }
            const float3 v = vertices.value[i];
            const byte4 w = weights.value[i];
            posed[i] = w.x < bones->length && w.y < bones->length ? zox_tst_skin_vertex_move(s, v, w) : v;
            // to its piece's parts' nearest points; blended ones (at a joint) fold as the body's skin there does
            float drift = w.z == 0 || w.z == 255 || w.x == w.y ? 1000000 : 0;
            for (int b = 0; drift && b < bones->length; b++) {
                if (!allowed[piece - 1][b]) {
                    continue;
                }
                const entity slot = zox_getv(bones->value[b], BoneSlot);
                const float3 low = float3_sub(float3_scale(byte3_to_float3(zox_getv(slot, PartPosition)), scale), bounds);
                const float3 high = float3_add(low, float3_scale(byte3_to_float3(zox_getv(slot, PartSize)), scale));
                const float3 near = { float_min(float_max(v.x, low.x), high.x), float_min(float_max(v.y, low.y), high.y),
                    float_min(float_max(v.z, low.z), high.z) };
                const float rest = float3_length(float3_sub(near, v));
                const float now = float3_length(float3_sub(zox_tst_skin_move(s, b, near), posed[i]));
                drift = float_min(drift, fabsf(now - rest) / voxel);
            }
            worst = float_max(worst, drift);
            drifted += drift > zox_tst_skin_tolerance;
        }
        for (int f = 0; f < length / 4; f++) {
            if (!skin[f * 4]) {
                continue;
            }
            for (int k = 0; k < 4; k++) {
                const int a = f * 4 + k, b = f * 4 + (k + 1) % 4;
                if (zox_tst_skin_joined(s->parents, weights.value[a], weights.value[b])) {
                    continue;
                }
                const float rest = float3_length(float3_sub(vertices.value[a], vertices.value[b]));
                const float now = float3_length(float3_sub(posed[a], posed[b]));
                longest = float_max(longest, (now - rest) / voxel);
                stretched += now - rest > zox_tst_skin_tolerance * voxel;
            }
        }
        zox_log("[tst] [%s] pose [%s]: [%i] clothes vertices off their parts (worst [%.1f] voxels), [%i] edges stretched (most [%.1f])",
            name, s->pose->name, drifted, worst, stretched, longest);
        zox_tst_check(!drifted && !stretched, "[%s] pose [%s]: [%i] clothes vertices left their parts by [%.1f] voxels, [%i] edges stretched by [%.1f]",
            name, s->pose->name, drifted, worst, stretched, longest);
    }
    free(posed);
    free(s);
    free(skin);
    free(pieces);
    dispose_MeshIndicies(&indicies);
    dispose_MeshVertices(&vertices);
    dispose_BoneIndexes(&weights);
}
