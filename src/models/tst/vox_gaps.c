// tst: vox_gaps, a smashable vox's gaps and pieces (fun/gaps.c), pure: a hollow box, a voxel thick
//  - frame 0 is the whole box; each frame the voxels left are the box's own, fewer than the frame before (so going back
//    puts them back, last gone first), some gone on the first
//  - another hit takes more by a frame; the same seed and hits the same gaps
//  - on the last frame: each voxel left is one piece's, their counts and own voxels together all that's left, no two
//    pieces touching
//  - run: bash bsh/tst.sh vox_gaps
#define zox_tst_vg_depth 5
#define zox_tst_vg_length 32
#define zox_tst_vg_volume (zox_tst_vg_length * zox_tst_vg_length * zox_tst_vg_length)
#define zox_tst_vg_last 8

static byte zox_tst_vg_solid(int x, int y, int z) {
    const int end = zox_tst_vg_length - 1;
    return !x || !y || !z || x == end || y == end || z == end ? 1 + (x + y + z) % 3 : 0;
}

// a frame's voxels left; wrong counts those not the box's own
static int zox_tst_vg_left(const VoxelNode* source, const byte* cracks, byte frame, int* wrong) {
    VoxelNode voxels = { 0 };
    vox_gap_frame(&voxels, source, cracks, zox_tst_vg_depth, frame);
    int left = 0;
    for (int i = 0; i < zox_tst_vg_volume; i++) {
        const byte3 at = { i / (zox_tst_vg_length * zox_tst_vg_length), i / zox_tst_vg_length % zox_tst_vg_length, i % zox_tst_vg_length };
        const byte value = getv_VoxelNode(&voxels, zox_tst_vg_depth, at);
        left += value != 0;
        *wrong += value && value != zox_tst_vg_solid(at.x, at.y, at.z);
    }
    collapse_VoxelNode(&voxels);
    return left;
}

static void zox_tst_vg_pieces(const VoxelNode* source, const byte* cracks, const VoxGapSites* sites, int left) {
    byte* pieces_of = malloc(zox_tst_vg_volume);
    VoxPiece pieces[vox_gap_sites_max];
    vox_gap_pieces(source, cracks, zox_tst_vg_depth, sites, zox_tst_vg_last, pieces_of, pieces);
    int counted = 0, voxels = 0, touching = 0;
    for (byte s = 0; s < sites->count; s++) {
        counted += pieces[s].count;
        VoxelNode own = { 0 };
        const byte depth = vox_piece_voxels(&own, source, zox_tst_vg_depth, pieces_of, s, &pieces[s]);
        const int3 size = vox_piece_size(&pieces[s]);
        for (int x = 0; x < size.x; x++) for (int y = 0; y < size.y; y++) for (int z = 0; z < size.z; z++) {
            voxels += getv_VoxelNode(&own, depth, (byte3) { x, y, z }) != 0;
        }
        collapse_VoxelNode(&own);
    }
    const int steps[3] = { zox_tst_vg_length * zox_tst_vg_length, zox_tst_vg_length, 1 };
    for (int i = 0; i < zox_tst_vg_volume; i++) {
        for (byte a = 0; a < 3; a++) {
            const int next = i / steps[a] % zox_tst_vg_length < zox_tst_vg_length - 1 ? i + steps[a] : i;
            touching += pieces_of[i] != 255 && pieces_of[next] != 255 && pieces_of[i] != pieces_of[next];
        }
    }
    free(pieces_of);
    zox_log("[tst] [metric] vox_gaps [%i] pieces of [%i] voxels, [%i] touching", sites->count, voxels, touching);
    zox_tst_check(sites->count >= 6, "only [%i] pieces", sites->count);
    zox_tst_check(counted == left && voxels == left, "the pieces count [%i] and hold [%i] voxels of the [%i] left", counted, voxels, left);
    zox_tst_check(!touching, "[%i] voxels touch another piece", touching);
}

void zox_tst_vox_gaps_check(ecs* world) {
    (void) world;
    VoxelNode source = { 0 };
    int whole = 0;
    for (int x = 0; x < zox_tst_vg_length; x++) for (int y = 0; y < zox_tst_vg_length; y++) for (int z = 0; z < zox_tst_vg_length; z++) {
        const byte value = zox_tst_vg_solid(x, y, z);
        whole += value != 0;
        set_VoxelNode(&source, zox_tst_vg_depth, (byte3) { x, y, z }, value);
    }
    VoxGapSites sites;
    vox_gap_sites(&source, zox_tst_vg_depth, 777, &sites);
    byte* cracks = malloc(zox_tst_vg_volume);
    byte* again = malloc(zox_tst_vg_volume);
    memset(cracks, 255, zox_tst_vg_volume);
    memset(again, 255, zox_tst_vg_volume);
    vox_gaps_hit(cracks, &source, zox_tst_vg_depth, &sites, (float3) { 0.5f, 0.5f, 1 }, 1, zox_tst_vg_last);
    vox_gaps_hit(again, &source, zox_tst_vg_depth, &sites, (float3) { 0.5f, 0.5f, 1 }, 1, zox_tst_vg_last);
    zox_tst_check(!memcmp(cracks, again, zox_tst_vg_volume), "the same hit made other gaps");
    int wrong = 0, last = zox_tst_vg_left(&source, cracks, 0, &wrong), third = 0;
    zox_tst_check(last == whole, "undamaged it has [%i] voxels, not its [%i]", last, whole);
    for (byte frame = 1; frame <= zox_tst_vg_last; frame++) {
        const int left = zox_tst_vg_left(&source, cracks, frame, &wrong);
        zox_tst_check(left < last, "frame [%i] left [%i] voxels, [%i] before it", frame, left, last);
        third = frame == 3 ? left : third;
        last = left;
    }
    vox_gaps_hit(again, &source, zox_tst_vg_depth, &sites, (float3) { 0.5f, 0.5f, 0 }, 2, zox_tst_vg_last);
    const int more = zox_tst_vg_left(&source, again, 3, &wrong);
    zox_log("[tst] [metric] vox_gaps whole [%i], frame 3 [%i], hit twice [%i], last frame [%i]", whole, third, more, last);
    zox_tst_check(more < third, "a second hit left [%i] voxels, one [%i]", more, third);
    zox_tst_check(!wrong, "[%i] voxels aren't its own", wrong);
    zox_tst_vg_pieces(&source, cracks, &sites, last);
    free(cracks);
    free(again);
    collapse_VoxelNode(&source);
}
