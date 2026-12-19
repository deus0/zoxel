// NOTE: Slots are spawned once parts are attached here
byte zox_dbg_extraheads = 0; // 16;

// TODO: Spawn location of head: Half chest + half head sizes, minus half head size (cornered spawn location)

// NOTE: Spawns in body parts from Realm
void character_body_spawn_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GenerateCharacter);
    zox_sys_out(BodyDirty);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(GenerateCharacter, state);
        zox_sys_o(BodyDirty, body_dirty);
        if (state->value != zox_dirty_active) {
            continue;
        }
        // its build from its seed, in its kind's range (fun/build.c); kept once it has one (a saved character's)
        if (!zox_has(e, BodyBuild) && zox_has(e, Seed)) {
            const float4 range = zox_has(e, BodyBuildRange) ? zox_getv(e, BodyBuildRange) : body_build_range_any;
            zox_setv(e, BodyBuild, body_build_from_seed((uint) zox_getv(e, Seed), range));
        }
        // flatten children items into array
        entity realm = zox_get_link(world, e, RealmLink);
        entity_array_d* items = zox_children_collect(world, realm, zox_id(Item));
        const entity* realm_items = items->data;
        const uint realm_items_length = items->size;
        // pick core
        //bsize->value = byte3_zero;
        // We can add first to the character then set body dirty
        entity realm_chest = find_slot_type(world, realm_items, realm_items_length, zox_slot_core);
        entity realm_head = find_slot_type(world, realm_items, realm_items_length, zox_slot_head);
        entity realm_hips = find_slot_type(world, realm_items, realm_items_length, zox_slot_hips);
        entity realm_thigh = find_slot_type(world, realm_items, realm_items_length, zox_slot_lthigh);
        entity realm_calf = find_slot_type(world, realm_items, realm_items_length, zox_slot_lcalf);
        entity realm_foot = find_slot_type(world, realm_items, realm_items_length, zox_slot_lfoot);
        entity realm_shoulder = find_slot_type(world, realm_items, realm_items_length, zox_slot_lshoulder);
        entity realm_bicep = find_slot_type(world, realm_items, realm_items_length, zox_slot_lbicep);
        entity realm_forearm = find_slot_type(world, realm_items, realm_items_length, zox_slot_lforearm);
        entity realm_hand = find_slot_type(world, realm_items, realm_items_length, zox_slot_lhand);
        dispose_entity_array_d(items);
        if (!realm_chest) {
            zox_logw("Realm Chest Part not found.");
            continue;
        }
        // Debug our parts
        if (dbg_log) {
            zox_dbg_body_part(world, realm_chest);
            zox_dbg_body_part(world, realm_head);
            zox_dbg_body_part(world, realm_shoulder);
            zox_dbg_body_part(world, realm_bicep);
            zox_dbg_body_part(world, realm_forearm);
            zox_dbg_body_part(world, realm_hand);
            zox_dbg_body_part(world, realm_hips);
            zox_dbg_body_part(world, realm_thigh);
            zox_dbg_body_part(world, realm_calf);
            zox_dbg_body_part(world, realm_foot);
        }
        // Get our Core Slot
        entity chest_slot = zox_get_child_by_id(world, e, zox_id(Body));
        // now add them all sequentially to the body
        if (!zox_valid(chest_slot)) {
            zox_logw("No chest slot on character [%s]", zox_get_name(e));
            continue;
        }
        // Spawn our user body
        // Attach Core Part
        const entity chest_part = spawn_user_item_body(world, e, realm_chest, zox_slot_core);
        zox_set_link(world, chest_slot, DataLink, chest_part);
        // Trigger early, incase we cannot keep growing body
        // dirty->value = zox_dirty_trigger;
        body_dirty->value = zox_generate_body_start;
        // each part's gear slots (a shirt's and armour's over the chest), from its definitions (the game's data)
        part_slot_spawn_gear(world, chest_slot, realm_chest, part_side_any);
        // Given our chest spawned, we can spawn slots now
        // Sub Slots
        entity eslot_head = spawn_part_slot_child(world, chest_slot, realm_chest, zox_slot_head);
        entity eslot_hips = spawn_part_slot_child(world, chest_slot, realm_chest, zox_slot_hips);
        entity eslot_lshoulder = spawn_part_slot_child(world, chest_slot, realm_chest, zox_slot_lshoulder);
        entity eslot_rshoulder = spawn_part_slot_child(world, chest_slot, realm_chest, zox_slot_rshoulder);
        // Now add parts to those slots
        // NOTE: This is head branch
        if (realm_head)
        {
            entity head = spawn_user_item_body(world, e, realm_head, zox_slot_head);
            zox_set_link(world, eslot_head, DataLink, head);
            part_slot_spawn_gear(world, eslot_head, realm_head, part_side_any);
        }
        // Test slot systems
        // byte positions are limited
        // TODO: FIx Glitch when out of bounds
        // NOTE: This is legs branch
        if (realm_hips) {
            entity hips = spawn_user_item_body(world, e, realm_hips, zox_slot_hips);
            zox_set_link(world, eslot_hips, DataLink, hips);
            zox_add(hips, Hips);
            part_slot_spawn_gear(world, eslot_hips, realm_hips, part_side_any);
            // Sub Slots
            entity eslot_lthigh = spawn_part_slot_child(world, eslot_hips, realm_hips, zox_slot_lthigh);
            entity eslot_rthigh = spawn_part_slot_child(world, eslot_hips, realm_hips, zox_slot_rthigh);
            if (realm_thigh && !zox_has(e, Ghost)) {    // a ghost has none: below its hips it streams away
                // Attach Parts [Thighs]
                entity lthigh = spawn_user_item_body(world, e, realm_thigh, zox_slot_lthigh);
                entity rthigh = spawn_user_item_body(world, e, realm_thigh, zox_slot_rthigh);
                zox_set_link(world, eslot_lthigh, DataLink, lthigh);
                zox_set_link(world, eslot_rthigh, DataLink, rthigh);
                zox_add(lthigh, Thigh);
                zox_add(rthigh, Thigh);
                part_slot_spawn_gear(world, eslot_lthigh, realm_thigh, part_side_left);
                part_slot_spawn_gear(world, eslot_rthigh, realm_thigh, part_side_right);
                // Sub Slots [Calfs]
                entity eslot_lcalf = spawn_part_slot_child(world, eslot_lthigh, realm_thigh, zox_slot_lcalf);
                entity eslot_rcalf = spawn_part_slot_child(world, eslot_rthigh, realm_thigh, zox_slot_rcalf);
                if (realm_calf) {
                    // Attach Parts [Calfs]
                    const entity lcalf = spawn_user_item_body(world, e, realm_calf, zox_slot_lcalf);
                    const entity rcalf = spawn_user_item_body(world, e, realm_calf, zox_slot_rcalf);
                    zox_set_link(world, eslot_lcalf, DataLink, lcalf);
                    zox_set_link(world, eslot_rcalf, DataLink, rcalf);
                    part_slot_spawn_gear(world, eslot_lcalf, realm_calf, part_side_left);
                    part_slot_spawn_gear(world, eslot_rcalf, realm_calf, part_side_right);
                    // Sub Slots [Calfs]
                    entity eslot_lfoot = spawn_part_slot_child(world, eslot_lcalf, realm_calf, zox_slot_lfoot);
                    entity eslot_rfoot = spawn_part_slot_child(world, eslot_rcalf, realm_calf, zox_slot_rfoot);
                    if (realm_foot) {
                        // Attach Parts [Calfs]
                        const entity lfoot = spawn_user_item_body(world, e, realm_foot, zox_slot_lfoot);
                        const entity rfoot = spawn_user_item_body(world, e, realm_foot, zox_slot_rfoot);
                        zox_set_link(world, eslot_lfoot, DataLink, lfoot);
                        zox_set_link(world, eslot_rfoot, DataLink, rfoot);
                        part_slot_spawn_gear(world, eslot_lfoot, realm_foot, part_side_left);
                        part_slot_spawn_gear(world, eslot_rfoot, realm_foot, part_side_right);
                    }
                }
            }
        }
        // NOTE: This is Arms Branch
        if (realm_shoulder) {
            // Attach Parts
            entity lshoulder = spawn_user_item_body(world, e, realm_shoulder, zox_slot_lshoulder);
            entity rshoulder = spawn_user_item_body(world, e, realm_shoulder, zox_slot_rshoulder);
            zox_set_link(world, eslot_lshoulder, DataLink, lshoulder);
            zox_set_link(world, eslot_rshoulder, DataLink, rshoulder);
            // NOTE: Tag this here for now as it's based on side of body
            zox_add(lshoulder, ArmPart);
            zox_add(rshoulder, ArmPart);
            zox_add(lshoulder, Shoulder);
            zox_add(rshoulder, Shoulder);
            part_slot_spawn_gear(world, eslot_lshoulder, realm_shoulder, part_side_left);
            part_slot_spawn_gear(world, eslot_rshoulder, realm_shoulder, part_side_right);
            // Sub Slots [Biceps]
            entity eslot_lbicep = spawn_part_slot_child(world, eslot_lshoulder, realm_shoulder, zox_slot_lbicep);
            entity eslot_rbicep = spawn_part_slot_child(world, eslot_rshoulder, realm_shoulder, zox_slot_rbicep);
            if (realm_bicep) {
                // Attach Parts
                entity lbicep = spawn_user_item_body(world, e, realm_bicep, zox_slot_lbicep);
                entity rbicep = spawn_user_item_body(world, e, realm_bicep, zox_slot_rbicep);
                zox_set_link(world, eslot_lbicep, DataLink, lbicep);
                zox_set_link(world, eslot_rbicep, DataLink, rbicep);
                // Tag Parts
                zox_add(lbicep, ArmPart);
                zox_add(rbicep, ArmPart);
                part_slot_spawn_gear(world, eslot_lbicep, realm_bicep, part_side_left);
                part_slot_spawn_gear(world, eslot_rbicep, realm_bicep, part_side_right);
                // Sub Slots
                entity eslot_lforearm = spawn_part_slot_child(world, eslot_lbicep, realm_bicep, zox_slot_lforearm);
                entity eslot_rforearm = spawn_part_slot_child(world, eslot_rbicep, realm_bicep, zox_slot_rforearm);
                if (realm_forearm) {
                    // Attach Parts
                    entity lforearm = spawn_user_item_body(world, e, realm_forearm, zox_slot_lforearm);
                    entity rforearm = spawn_user_item_body(world, e, realm_forearm, zox_slot_rforearm);
                    zox_set_link(world, eslot_lforearm, DataLink, lforearm);
                    zox_set_link(world, eslot_rforearm, DataLink, rforearm);
                    zox_add(lforearm, ArmPart);
                    zox_add(rforearm, ArmPart);
                    part_slot_spawn_gear(world, eslot_lforearm, realm_forearm, part_side_left);
                    part_slot_spawn_gear(world, eslot_rforearm, realm_forearm, part_side_right);
                    // Sub Slots
                    entity eslot_lhand = spawn_part_slot_child(world, eslot_lforearm, realm_forearm, zox_slot_lhand);
                    entity eslot_rhand = spawn_part_slot_child(world, eslot_rforearm, realm_forearm, zox_slot_rhand);
                    if (realm_hand) {
                        // Attach Parts
                        entity lhand = spawn_user_item_body(world, e, realm_hand, zox_slot_lhand);
                        entity rhand = spawn_user_item_body(world, e, realm_hand, zox_slot_rhand);
                        zox_set_link(world, eslot_lhand, DataLink, lhand);
                        zox_set_link(world, eslot_rhand, DataLink, rhand);
                        zox_add(lhand, Hand);
                        zox_add(rhand, Hand);
                        zox_add(lhand, ArmPart);
                        zox_add(rhand, ArmPart);
                        part_slot_spawn_gear(world, eslot_lhand, realm_hand, part_side_left);
                        part_slot_spawn_gear(world, eslot_rhand, realm_hand, part_side_right);
                    }
                }
            }
        }
        // Testing
        entity pslot1 = eslot_head;
        entity pslot2 = pslot1;
        entity pslot3 = pslot1;
        entity pslot4 = pslot1;
        entity pslot5 = pslot1;
        for (byte j = 0; j < zox_dbg_extraheads; j++) {
            entity pslot;
            int slot_rand = rand_range(1, 100);
            if (slot_rand >= 80) {
                pslot1 = spawn_body_slot(world, pslot1, body_anchor_top, zox_slot_head);
                pslot = pslot1;
            } else if (slot_rand >= 60) {
                pslot2 = spawn_body_slot(world, pslot2, body_anchor_left, zox_slot_head);
                pslot = pslot2;
            } else if (slot_rand >= 40) {
                pslot3 = spawn_body_slot(world, pslot3, body_anchor_right, zox_slot_head);
                pslot = pslot3;
            } else if (slot_rand >= 20) {
                pslot4 = spawn_body_slot(world, pslot4, body_anchor_forward, zox_slot_head);
                pslot = pslot4;
            } else {
                pslot5 = spawn_body_slot(world, pslot5, body_anchor_back, zox_slot_head);
                pslot = pslot5;
            }
            entity e2 = spawn_user_item_body(world, e, realm_head, zox_slot_head);
            zox_set_link(world, pslot, DataLink, e2);
        }
        // TODO: Once we attach chest to this slot, we should spawn sub slots of chest onto the slot
    }
    zox_sys_on_end();
} zoxd_system(character_body_spawn_system);
