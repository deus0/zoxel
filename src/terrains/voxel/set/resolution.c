// called when resolution setting changed
void on_terrain_settings_changed(
    ecs *world,
    entity realm)
{
    if (!zox_has(realm, BlockLinks)) return;
    entity tilemap = zox_get_link(world, realm, Tilemap);
    generate_begin(world, tilemap, zox_id(GenerateTilemap));
}
