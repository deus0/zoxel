#include "slot_layout.c"
#include "slot_definitions.c"
#include "slot_tooltip.c"
#include "body_height.c"
#include "box_body.c"
#include "feet_removed.c"
#include "body_builds.c"

// tst: parts, every realm body part item's model generated voxels, and its icon texture has pixels
//  - bash bsh/tst.sh parts
#define zox_tst_parts_max 128
entity zox_tst_parts[zox_tst_parts_max];
int zox_tst_parts_count = 0;

int zox_tst_count_voxels(const VoxelNode* node) {
    if (is_closed_VoxelNode(node)) {
        return node->value != 0;
    } else if (is_linked_VoxelNode(node)) {
        return 1;
    } else if (has_children_VoxelNode(node)) {
        const VoxelNode* kids = (const VoxelNode*) node->ptr;
        int count = 0;
        for (int i = 0; i < octree_length; i++) {
            count += zox_tst_count_voxels(&kids[i]);
        }
        return count;
    }
    return 0;
}

// done: its model generated (not Generating) and its icon baked (pixels, not waiting to run)
//  (was 5s after the first part was seen, guessing they'd be done by then)
byte zox_tst_part_done(ecs* world, entity item) {
    const entity model = zox_get_link(world, item, ModelLink);
    const entity texture = zox_get_link(world, item, TextureLink);
    if (!zox_valid(model) || zox_has(model, Generating) || !zox_valid(texture) || !zox_has(texture, TextureData)) {
        return 0;
    }
    return zox_get(texture, TextureData)->length && !texture_generating(world, texture);
}

// the realm's body part items (prefabs, spawned at once in its items stage): what characters' body items copy
//  - was a probe of every BodyPart item seen while it waited, characters' copies too: their count was how many
//    characters had spawned by then (87 or 172 checks), and it stalled at [0/0] while a loaded machine booted
static inline int zox_tst_parts_collect(ecs* world, entity realm) {
    zox_tst_parts_count = 0;
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int j = 0; j < it.count; j++) {
            if (zox_has(it.entities[j], BodyPart) && zox_tst_parts_count < zox_tst_parts_max) {
                zox_tst_parts[zox_tst_parts_count++] = it.entities[j];
            }
        }
    }
    return zox_tst_parts_count;
}

byte zox_tst_parts_ready(ecs* world) {
    const entity realm = local_realm;
    if (!zox_valid(realm) || realm_generating(world, realm) || !zox_tst_parts_collect(world, realm)) {
        zox_tst_waiting = "the realm to generate its body parts";
        return 0;
    }
    int done = 0;
    for (int i = 0; i < zox_tst_parts_count; i++) {
        done += zox_tst_part_done(world, zox_tst_parts[i]);
    }
    static char waiting[128];
    snprintf(waiting, sizeof(waiting), "the realm's body part items generated with their icons: [%i/%i]", done, zox_tst_parts_count);
    zox_tst_waiting = waiting;
    zox_tst_progress(zox_tst_parts_count * 1000 + done);
    return done == zox_tst_parts_count;
}

void zox_tst_parts_check(ecs* world) {
    int checked = 0;
    // each part's model seeded its own (its colours and sprinkles come from it): all seeds were 0, 2026-11-14
    lint first_seed = 0;
    byte seeds_differ = 0;
    for (int i = 0; i < zox_tst_parts_count; i++) {
        entity item = zox_tst_parts[i];
        if (!zox_valid(item)) {
            continue;
        }
        checked++;
        entity model = zox_get_link(world, item, ModelLink);
        zox_tst_check(zox_valid(model), "part [%s] has no ModelLink", zox_getn(item));
        if (zox_valid(model)) {
            const lint seed = zox_has(model, Seed) ? zox_getv(model, Seed) : 0;
            seeds_differ |= checked > 1 && seed != first_seed;
            if (checked == 1) {
                first_seed = seed;
            }
            zox_tst_check(zox_has(model, VoxelNode), "part [%s] model [%s] has no VoxelNode",
                zox_getn(item), zox_getn(model));
            if (zox_has(model, VoxelNode)) {
                const VoxelNode* voxels = zox_get(model, VoxelNode);
                const int count = zox_tst_count_voxels(voxels);
                zox_log("[tst] part [%s] model [%s] voxels [%i] Generating [%i] seed [%lld]",
                    zox_getn(item), zox_getn(model), count, zox_has(model, Generating), (long long) seed);
                zox_tst_check(count, "part [%s] model [%s] has no voxels", zox_getn(item), zox_getn(model));
            }
        }
        // icon, rendered from the model
        entity texture = zox_get_link(world, item, TextureLink);
        zox_tst_check(zox_valid(texture), "part [%s] has no TextureLink", zox_getn(item));
        if (zox_valid(texture) && zox_has(texture, TextureData)) {
            const TextureData* data = zox_get(texture, TextureData);
            int pixels = 0;
            for (int j = 0; j < data->length; j++) {
                pixels += data->value[j].a != 0;
            }
            zox_tst_check(pixels, "part [%s] texture [%s] has no pixels ([%i] length)",
                zox_getn(item), zox_getn(texture), data->length);
        }
    }
    zox_log("[tst] body parts [%i]", checked);
    zox_tst_check(checked, "no body parts");
    zox_tst_check(checked < 2 || seeds_differ, "every body part model has the same seed [%lld]", (long long) first_seed);
}

void zox_tsts_parts(ecs* world) {
    zox_tsts_parts_slot_layout(world);
    zox_tsts_part_slot_definitions(world);
    zox_tsts_slot_tooltip(world);
    zox_tsts_body_height(world);
    zox_tst_add("feet_removed", zox_tst_feet_removed_ready, zox_tst_feet_removed_check, 60);
    zox_tst_set_setup("feet_removed", NULL, 1);
    zox_tsts_body_builds(world);
#ifndef zox_module_universe
    zox_tst_add("parts", zox_tst_parts_ready, zox_tst_parts_check, 90);
    zox_tst_set_args("parts", "--window 128x128");
    zox_tst_set_app("parts");
#endif
}
