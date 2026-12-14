// a dropped item's body: it pops out (a hop a little away, as borderlands' loot, turning), falls, tumbles and settles
//  on its terrain by its physics, never hovering; its box its item's size (doc/modules/physics.md)
#define pickup_pop_up 2.5f          // metres a second up, a hop about its size
#define pickup_pop_out 0.6f         // and out, a random way
#define pickup_pop_spin 9.0f        // radians a second at most, about each axis
#define pickup_coin_bounce 0.35f    // a coin's landing keeps this much (Bounce), others none

static inline float pickup_spin() {
    return pickup_pop_spin * ((zox_rand() % 201) / 100.0f - 1);
}

void drop_pickup(ecs* world, entity pickup, entity terrain, float3 half) {
    const float angle = (zox_rand() % 360) * degrees_to_radians;
    zox_remove(pickup, EternalRotation);    // physics turns it now
    zox_set_link(world, pickup, TerrainLink, terrain);
    zox_setv(pickup, Bounds3D, half);
    zox_setv(pickup, Velocity3D, ((float3) { cosf(angle) * pickup_pop_out, pickup_pop_up, sinf(angle) * pickup_pop_out }));
    zox_setv(pickup, Acceleration3D, float3_zero);
    zox_setv(pickup, Gravity3D, zox_default_gravity);
    zox_setv(pickup, Grounded, 0);
    zox_add(pickup, Frictioned);
    zox_setv(pickup, Omega3D, ((float3) { pickup_spin(), pickup_spin(), pickup_spin() }));
    zox_setv(pickup, Alpha3D, float3_zero);
}

// an item's: its box its size in the world, a coin bouncing
void drop_item_pickup(ecs* world, entity pickup, entity terrain, entity meta, float scale) {
    drop_pickup(world, pickup, terrain, float3_scale(item_mesh_size(world, meta, scale), 0.5f));
    if (zox_has(meta, Coin)) {
        zox_setv(pickup, Bounce, pickup_coin_bounce);
    }
}

// picked up, a body stops being one: drawn to its picker (lerp_to_entity), through blocks
void pickup_body_stop(ecs* world, entity pickup) {
    if (zox_has(pickup, Gravity3D)) {
        zox_add(pickup, NoClip);
        zox_add(pickup, DisableGravity);
        zox_setv(pickup, Velocity3D, float3_zero);
        zox_setv(pickup, Omega3D, float3_zero);
    }
}
