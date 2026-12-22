entity spawn_pickup_basic(
    ecs *world,
    float3 position)
{
    entity e = spawn_cube(
        world,
        prefab_pickup_basic,
        position,
        item_pickup_scale); // 0.125f);
    zox_name("pickup_basic");
    return e;
}

entity2 spawn_pickup_cube_texture(
    ecs* world,
    float3 position,
    float scale,
    entity texture)
{
    entity e = zox_ins(world, prefab_pickup);
    zox_name("pickup");
    zox_setv(e, Position3D, position);
    zox_setv(e, Scale1, scale);
    entity cube;
    if (zox_valid(texture)) {
        cube = spawn_cube_textured(
            world,
            prefab_cube_textured,
            texture,
            float3_zero,
            scale);
    } else {
        cube = spawn_cube(
            world,
            prefab_cube,
            float3_zero,
            scale);
    }
    zox_set_parent(world, cube, e);
    // tag local transform
    zox_setv(cube, LocalPosition3D, float3_zero);
    zox_setv(cube, LocalScale1, 1); // scale);
    return (entity2) {
        e,
        cube
    };
}

entity2 spawn_pickup_block(
    ecs* world,
    entity block,
    float3 position,
    float scale)
{
    entity pickup_texture = get_item_block_texture(world, block);
    return spawn_pickup_cube_texture(
        world,
        position,
        scale,
        pickup_texture);
}

// an item in the world: a body on its terrain (drop_pickup), or held where it's put without one (a display)
entity spawn_item_world_from_meta(
    ecs* world,
    entity realm,
    entity terrain,
    entity meta,
    float3 position,
    float scale)
{
    entity pickup = zox_ins(world, prefab_pickup);
    zox_set_unique_name(pickup, "pickup");
    zox_setv(pickup, Position3D, position);
    zox_setv(pickup, PickupTime, zox_current_time + pickup_delay);
    zox_link(world, pickup, ItemLink, meta);
    zox_set_parent(world, pickup, realm);
    spawn_item_mesh(world, pickup, meta, scale);
    if (zox_valid(terrain)) {
        drop_item_pickup(world, pickup, terrain, meta, scale);
    }
    return pickup;
}

entity spawn_item_world(
    ecs* world,
    entity realm,
    entity terrain,
    entity item,
    float3 position,
    float scale)
{
    entity meta = zox_get_prefab(world, item);
    entity pickup = spawn_item_world_from_meta(
        world,
        realm,
        terrain,
        meta,
        position,
        scale);
    if (zox_has(item, Quantity)) {
        byte quantity = zox_getv(item, Quantity);
        zox_setv(pickup, Quantity, quantity);
    }
    return pickup;
}
