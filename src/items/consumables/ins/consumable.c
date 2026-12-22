// an item of model and its texture (its icon), in parent's items (a realm's), named for saved inventories
entity spawn_item_of(ecs* world, entity parent, const char* name, entity model, entity texture) {
    const entity e = spawn_realm_item2(world, prefab_item_active, name);
    zox_add(e, ItemVox);
    zox_set_link(world, e, ModelLink, model);
    zox_link(world, e, TextureLink, texture);
    zox_set_parent(world, e, parent);
    zox_set_persistent_name(world, e, name);   // saved inventories name it by its path (saves)
    return e;
}

// item made a consumable: eaten (its swing's times) to restore stat by value
void set_item_consumable(ecs* world, entity e, entity stat, float value, float warmup, float cooldown, float swing) {
    zox_add(e, ItemConsumable);
    zox_setv(e, RaycastRange, block_place_range);
    zox_setv(e, RaycastType, zox_raycast_type_none);  // only consumed, no gizmo
    zox_prefab_addc_user_timings(world, e);
    zox_setv(e, WarmupTime, warmup);
    zox_setv(e, CooldownTime, cooldown);
    zox_setv(e, SwingTime, swing);
    zox_setv(e, ConsumeValue, value);
    if (zox_valid(stat)) {
        zox_link(world, e, ConsumeStat, stat);
    }
}

// Spawns a consumable item: food, a model eaten to restore a stat
entity spawn_item_consumable(
    ecs* world,
    entity parent,
    const char* name,
    entity model,
    byte depth,
    entity texture_vox,
    byte face,
    entity consume_stat,
    float consume_value,
    byte dbg_log)
{
    if (!zox_valid(model)) {
        zox_loge("[spawn_item_consumable] Invalid Model");
        return 0;
    }
    const byte2 texture_size = byte2_single(octree_size(depth));
    const entity texture = spawn_texture_from_vox(world, texture_vox, texture_size, face);
    zox_set_parent(world, texture, parent);
    const entity e = spawn_item_of(world, parent, name, model, texture);
    // no cast: eaten at its swing's first bite; to the mouth, bites
    set_item_consumable(world, e, consume_stat, consume_value, 0, 1, 1);
    if (dbg_log) {
        zox_log("+ Consumable [%s]", name);
    }
    return e;
}
