// a 2D player's camera backed off till it shows this many of its terrain's tiles, top to bottom
void set_player2_view(ecs* world, entity player, entity terrain, float tiles) {
    const entity camera = zox_get_link(world, player, CameraLink);
    if (!zox_valid(camera) || !zox_valid(terrain)) {
        return;
    }
    float3 position = zox_getv(camera, Position3D);
    position.z = tiles * zox_getv(terrain, Scale1) / 2 / tanf(zox_getv(camera, FieldOfView) * degreesToRadians / 2);
    zox_setv(camera, Position3D, position);
}
