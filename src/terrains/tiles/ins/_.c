// a 2D body on a tile terrain: its box (size) at a position, solid tiles stop it (sys/collision.c)
void set_tile_body(ecs* world, entity e, entity terrain, float2 position, float2 size) {
    zox_setv(e, Position2, position);
    zox_setv(e, LastPosition2, position);
    zox_setv(e, Size2, size);
    zox_setv(e, Grounded, ground_state_air);
    zox_set_link(world, e, TerrainLink, terrain);
}
