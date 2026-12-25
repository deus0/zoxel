// a realm's kind of zoxball, an item that stacks, one used up a throw: its model whole and shut (held, dropped, its icon),
//  its halves' for the ball that's thrown, its colours (its shell, its band and its effects' Color), its power; another
//  kind is another of these, thrown, caught with and shown the same way
entity spawn_realm_item_zoxball(ecs* world, entity realm, const char* name, color shell, color glow, float power, byte depth) {
    const color under = { 58, 60, 78, 255 };
    const entity graph = spawn_model_nodegraph_zoxball_whole(world, realm, shell, under, glow);
    const entity model = spawn_blueprint_models(world, realm, graph, 1, name, depth, 1).y;
    const entity e = spawn_item_model(world, prefab_item_zoxball, realm, name, model, depth);
    zox_setv(e, Color, glow);
    zox_setv(e, ZoxballPower, power);
    const entity lid = spawn_zoxball_model(world, realm, shell, glow, depth, 1);
    const entity base = spawn_zoxball_model(world, realm, under, glow, depth, 0);
    zox_link(world, e, ZoxballLidModel, lid);
    zox_link(world, e, ZoxballBaseModel, base);
    return e;
}
