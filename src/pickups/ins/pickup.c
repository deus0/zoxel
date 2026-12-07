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

// pops a dropped item: it hops to a random spot nearby (within its block, so it can't land in one)
void pop_pickup(
    ecs* world,
    entity pickup,
    float3 position,
    float scale)
{
    const float radius = scale * 1.5f;
    const float angle = (zox_rand() % 360) * degrees_to_radians;
    const float distance = radius * (0.5f + 0.5f * (zox_rand() % 101) / 100.0f);
    const float3 end = (float3) {
        position.x + cosf(angle) * distance,
        position.y,
        position.z + sinf(angle) * distance
    };
    zox_add(pickup, PickupPop);
    zox_setv(pickup, PickupPopStart, position);
    zox_setv(pickup, PickupPopEnd, end);
    zox_setv(pickup, PickupPopHeight, scale * 2);
    zox_setv(pickup, PickupPopTime, zox_current_time);
}

entity spawn_item_world_from_meta(
    ecs* world,
    entity realm,
    entity meta,
    float3 position,
    float scale)
{
    // TODO: Spawn model clone here too
    entity pickup = zox_ins(world, prefab_pickup);
    zox_set_unique_name(pickup, "pickup");
    zox_setv(pickup, Position3D, position);
    pop_pickup(world, pickup, position, scale);
    zox_link(world, pickup, ItemLink, meta);
    zox_set_parent(world, pickup, realm);
    spawn_item_mesh(world, pickup, meta, scale);
    return pickup;
}

entity spawn_item_world(
    ecs* world,
    entity realm,
    entity item,
    float3 position,
    float scale)
{
    entity meta = zox_get_prefab(world, item);
    entity pickup = spawn_item_world_from_meta(
        world,
        realm,
        meta,
        position,
        scale);
    if (zox_has(item, Quantity)) {
        byte quantity = zox_getv(item, Quantity);
        zox_setv(pickup, Quantity, quantity);
    }
    return pickup;
}
