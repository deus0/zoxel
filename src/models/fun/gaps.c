// a smashable vox's gaps (VoxGaps): its cracks (VoxCracks: a voxel's frame, 255 never) are voxels gone, not black lines
//  - its voxels belong to pieces: each to its closest of a few sites, spread over its solid voxels by a seed; the gaps
//    follow the borders between two pieces, so what breaks off is what the gaps drew
//  - a hit opens the borders closest to it first, each frame a bit further and wider; on its last frame every border's
//    open, its pieces apart
//  - pure: a seed and the hits give the same gaps and pieces
#define vox_gap_sites_max 9
#define vox_gap_near 3.0f       // of 16 a block: a hit opens borders this close at once
#define vox_gap_width 1.15f     // of 16: a gap's half width at most, its hollow seen through a slanted one too
#define vox_gap_open 1.0f       // voxels: a border's thinnest gap, two pieces never touch over it
#define vox_gap_wobble 0.7f     // of 16: a border's wave, not a flat cut

typedef struct {
    float3 at[vox_gap_sites_max];
    byte count;
    float3 phase;   // its wave's
} VoxGapSites;

// what a break leaves of a piece: its voxels' box and how many
typedef struct {
    byte3 min;
    byte3 max;
    int count;
} VoxPiece;

// its pieces' sites: each the farthest from the others of a few solid voxels
void vox_gap_sites(const VoxelNode* voxels, byte depth, uint seed, VoxGapSites* sites) {
    const int length = octree_size(depth);
    uint state = seed_stream(seed, 77);
    *sites = (VoxGapSites) { .phase = { seed_next(&state) % 7, seed_next(&state) % 7, seed_next(&state) % 7 } };
    for (byte s = 0; s < vox_gap_sites_max; s++) {
        float best = 0;
        for (int tries = 0, found = 0; tries < 160 && found < 8; tries++) {
            const uint roll = seed_next(&state);
            const byte3 at = { roll % length, (roll >> 8) % length, (roll >> 16) % length };
            if (!getv_VoxelNode(voxels, depth, at)) {
                continue;
            }
            found++;
            const float3 p = { at.x + 0.5f, at.y + 0.5f, at.z + 0.5f };
            float closest = 1e9f;
            for (byte k = 0; k < s; k++) {
                closest = fminf(closest, float3_distance(p, sites->at[k]));
            }
            if (closest > best) {
                best = closest;
                sites->at[s] = p;
            }
        }
        if (best < 2) {
            break;      // no room for another
        }
        sites->count++;
    }
}

// a voxel's piece, and how far it is from the border to the next one (voxels)
static inline byte vox_gap_piece(const VoxGapSites* sites, int length, int x, int y, int z, float* border) {
    const float u = length / 16.0f, turn = 0.6f / u;
    const float3 p = {
        x + 0.5f + vox_gap_wobble * u * sinf(y * turn + sites->phase.x),
        y + 0.5f + vox_gap_wobble * u * sinf(z * turn + sites->phase.y),
        z + 0.5f + vox_gap_wobble * u * sinf(x * turn + sites->phase.z) };
    byte piece = 0;
    float closest = 1e9f;
    for (byte s = 0; s < sites->count; s++) {
        const float distance = float3_distance(p, sites->at[s]);
        if (distance < closest) {
            closest = distance;
            piece = s;
        }
    }
    *border = 1e9f;
    for (byte s = 0; s < sites->count; s++) {
        if (s != piece) {
            const float distance = float3_distance(p, sites->at[s]);
            *border = fminf(*border, (distance * distance - closest * closest) /
                (2 * float3_distance(sites->at[s], sites->at[piece])));
        }
    }
    return piece;
}

// a hit's gaps, on top of those there: at 0 to 1 each axis, its first frame, the last frame
void vox_gaps_hit(byte* cracks, const VoxelNode* voxels, byte depth, const VoxGapSites* sites, float3 at, byte first,
    byte last)
{
    const int length = octree_size(depth);
    const float u = length / 16.0f;
    const float3 hit = float3_scale(at, length);
    const float reach = length * 1.3f / int_max(1, last - 2);   // voxels further a frame
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        if (!getv_VoxelNode(voxels, depth, (byte3) { x, y, z })) {
            continue;
        }
        float border;
        vox_gap_piece(sites, length, x, y, z, &border);
        const byte always = border <= vox_gap_open;
        if (!always && border > vox_gap_width * u) {
            continue;
        }
        const float far_from = float3_distance((float3) { x + 0.5f, y + 0.5f, z + 0.5f }, hit) - vox_gap_near * u;
        const int frame = first + (int) (fmaxf(0, far_from) / reach + fmaxf(0, border - vox_gap_open * 0.5f) / (0.2f * u));
        byte* crack = &cracks[vox_crack_index(length, x, y, z)];
        if (frame <= last || always) {
            *crack = (byte) int_min(*crack, int_min(frame, last));
        }
    }
}

static inline byte vox_gap_left(byte value, byte crack, byte frame) {
    return value && crack > frame ? value : 0;
}

// the voxels left on a frame, from its own model's
void vox_gap_frame(VoxelNode* voxels, const VoxelNode* source, const byte* cracks, byte depth, byte frame) {
    const int length = octree_size(depth);
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        const byte3 at = { x, y, z };
        set_VoxelNode(voxels, depth, at, vox_gap_left(getv_VoxelNode(source, depth, at),
            cracks[vox_crack_index(length, x, y, z)], frame));
    }
    optimize_reduce_VoxelNode(voxels);
}

// the voxels left on a frame by piece: each its piece in pieces_of (255 gone or air), each piece's box and count
void vox_gap_pieces(const VoxelNode* source, const byte* cracks, byte depth, const VoxGapSites* sites, byte frame,
    byte* pieces_of, VoxPiece* pieces)
{
    const int length = octree_size(depth);
    for (byte s = 0; s < sites->count; s++) {
        pieces[s] = (VoxPiece) { .min = { 255, 255, 255 } };
    }
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        const byte3 at = { x, y, z };
        const int index = vox_crack_index(length, x, y, z);
        pieces_of[index] = 255;
        if (!sites->count || !vox_gap_left(getv_VoxelNode(source, depth, at), cracks[index], frame)) {
            continue;
        }
        float border;
        const byte s = pieces_of[index] = vox_gap_piece(sites, length, x, y, z, &border);
        VoxPiece* piece = &pieces[s];
        piece->min = (byte3) { byte_min(piece->min.x, x), byte_min(piece->min.y, y), byte_min(piece->min.z, z) };
        piece->max = (byte3) { byte_max(piece->max.x, x), byte_max(piece->max.y, y), byte_max(piece->max.z, z) };
        piece->count++;
    }
}

static inline int3 vox_piece_size(const VoxPiece* piece) {
    return (int3) { piece->max.x - piece->min.x + 1, piece->max.y - piece->min.y + 1, piece->max.z - piece->min.z + 1 };
}

// a piece's own voxels, its box's corner at 0; returns their depth
byte vox_piece_voxels(VoxelNode* voxels, const VoxelNode* source, byte depth, const byte* pieces_of, byte s,
    const VoxPiece* piece)
{
    const int3 size = vox_piece_size(piece);
    const byte piece_depth = pick_node_depth(size);
    const int length = octree_size(depth);
    for (int x = 0; x < size.x; x++) for (int y = 0; y < size.y; y++) for (int z = 0; z < size.z; z++) {
        const byte3 at = { piece->min.x + x, piece->min.y + y, piece->min.z + z };
        if (pieces_of[vox_crack_index(length, at.x, at.y, at.z)] == s) {
            set_VoxelNode(voxels, piece_depth, (byte3) { x, y, z }, getv_VoxelNode(source, depth, at));
        }
    }
    optimize_reduce_VoxelNode(voxels);
    return piece_depth;
}
