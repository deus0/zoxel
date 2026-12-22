// tst: cave_worms, a region's worms are open all along, each chunk carved by its own region alone (regions.c)
//  - every half block along each worm's segments is air, through chunk borders and, at its joints, the regions beside
//  - each segment starts where the one before it ended, and a worm ends in the region beside or in another worm
//  - round each joint every block is as all the regions together would carve it: no seam over the edge
//  - all four edges are crossed; the region made again from its seed has the same segments
//  - the antithesis: with the regions beside it empty, the paths over its edges aren't air
//  - run: bash bsh/tst.sh cave_worms
static int zox_tst_cave_blocked(ecs* world, const CaveSegments* s, byte regions, int* steps) {
    int blocked = 0;
    for (int j = 0; j < s->length; j++) {
        const float length = float3_distance(s->value[j].start, s->value[j].end);
        for (float d = 0; d <= length; d += 0.5f) {
            blocked += !zox_tst_cave_open(world, zox_tst_cave_block(float3_lerp(s->value[j].start, s->value[j].end, d / length)), regions);
            (*steps)++;
        }
    }
    return blocked;
}

// the blocks round each of a worm's joints where a chunk, carved by its own region alone, isn't as every region's
//  segments together say: a seam over the edge
static int zox_tst_cave_seams(ecs* world, const CaveSegments* s, int2 low, int2 high, int* open) {
    int seams = 0;
    for (byte k = 0; k < 2; k++) {
        const CaveSegment* joint = &s->value[k ? s->length - 1 : 0];
        const float3 out = k ? joint->end : joint->start;
        if (out.x >= low.x && out.z >= low.y && out.x < high.x && out.z < high.y) {
            continue;
        }
        const int reach = cave_joint_reach + 8;
        const int3 middle = zox_tst_cave_block(float3_mid(joint->start, joint->end));
        const int3 from = int3_sub(middle, int3_single(reach)), to = int3_add(middle, int3_single(reach));
        CaveSegments all = { 0 };
        for (byte r = 0; r < zox_tst_cave_regions_count - 1; r++) {
            cave_segments_in(world, zox_tst_cave_regions[r], from, to, &all);
        }
        // chunk by chunk, as the last one carved is kept
        for (int cx = floor_div(from.x, 16); cx <= floor_div(to.x, 16); cx++)
        for (int cy = floor_div(from.y, 16); cy <= floor_div(to.y, 16); cy++)
        for (int cz = floor_div(from.z, 16); cz <= floor_div(to.z, 16); cz++) for (int i = 0; i < 4096; i++) {
            const int3 p = { cx * 16 + i % 16, cy * 16 + i / 16 % 16, cz * 16 + i / 256 };
            if (p.x < from.x || p.y < from.y || p.z < from.z || p.x > to.x || p.y > to.y || p.z > to.z ||
                p.y <= -render_distance_y * 16) {
                continue;
            }
            const byte air = zox_tst_cave_open(world, p, zox_tst_cave_regions_count - 1);
            seams += air != cave_voxel_open(&all, p, 1);
            *open += air;
        }
        dispose_CaveSegments(&all);
    }
    return seams;
}

static void zox_tst_cave_worms_check(ecs* world) {
    const entity region = zox_tst_cave_regions[0];
    const int2 low = zox_getv(region, BlockPosition2), high = int2_add(low, zox_getv(region, BlockSize2));
    entity worms[zox_children_capacity], again[zox_children_capacity];
    const uint count = zox_tst_cave_region_worms(world, region, worms);
    const uint again_count = zox_tst_cave_region_worms(world, zox_tst_cave_regions[zox_tst_cave_regions_count - 1], again);
    int steps = 0, blocked = 0, alone_steps = 0, alone = 0, broken = 0, loose = 0, differ = count != again_count;
    int edges[4] = { 0 }, seams = 0, joints_open = 0;
    for (uint i = 0; i < count; i++) {
        const CaveSegments* s = zox_get(worms[i], CaveSegments);
        if (!s->length) {
            loose++;
            continue;
        }
        blocked += zox_tst_cave_blocked(world, s, zox_tst_cave_regions_count - 1, &steps);
        alone += zox_tst_cave_blocked(world, s, 1, &alone_steps);
        seams += zox_tst_cave_seams(world, s, low, high, &joints_open);
        for (int j = 1; j < s->length; j++) {
            broken += float3_distance(s->value[j].start, s->value[j - 1].end) > 0;
        }
        const float3 end = s->value[s->length - 1].end;
        byte joined = end.x < low.x || end.z < low.y || end.x > high.x || end.z > high.y;
        for (uint k = 0; k < count && !joined; k++) {
            joined = k != i && cave_voxel_open(zox_get(worms[k], CaveSegments), zox_tst_cave_block(end), 1);
        }
        loose += !joined;
        const float3 ends[2] = { s->value[0].start, end };
        for (byte k = 0; k < 2; k++) {
            edges[0] += ends[k].x < low.x;
            edges[1] += ends[k].z < low.y;
            edges[2] += ends[k].x > high.x;
            edges[3] += ends[k].z > high.y;
        }
        if (i < again_count) {
            const CaveSegments* b = zox_get(again[i], CaveSegments);
            differ += b->length != s->length || memcmp(b->value, s->value, s->length * sizeof(CaveSegment));
        }
    }
    zox_log("[tst] [metric] cave_worms [%i] worms, [%i] steps, [%i] blocked, [%i] without the regions beside", count, steps, blocked, alone);
    zox_tst_check(count && steps && !blocked, "[%i] worms, [%i] of [%i] steps along them aren't air", count, blocked, steps);
    zox_tst_check(alone, "the paths over its edges are air without the regions beside");
    zox_tst_check(joints_open && !seams, "[%i] blocks round its joints differ from every region carving there, [%i] open", seams, joints_open);
    zox_tst_check(!broken, "[%i] segments don't start where the one before ended", broken);
    zox_tst_check(!loose, "[%i] worms end in neither a worm nor the region beside", loose);
    for (byte k = 0; k < 4; k++) {
        zox_tst_check(edges[k] == cave_edge_joints, "edge [%i] is crossed [%i] times, not [%i]", k, edges[k], cave_edge_joints);
    }
    zox_tst_check(!differ, "[%i] worms differ in the region made again", differ);
}
