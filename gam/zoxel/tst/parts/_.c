// game tests of parts: they play the game (the player, controllers/tst)
#include "clothes_skin.c"
#include "clothes.c"
#include "chicken_head.c"

static void zox_tst_realm_shapes_disposal(ecs* world) {
    const entity realm = zox_new();
    zox_add(realm, Realm);
    spawn_realm_shapes(world, realm);
    const entity shape = child_named(world, realm, zox_id(Shape3), "cranium");
    const entity disc = child_named(world, realm, zox_id(Shape2), "disc");
    const color skin = { 174, 121, 94, 255 }, eyes = { 30, 30, 30, 255 };
    const entity first = spawn_blueprint_head_in_realm(world, realm, byte3_single(16), nodegraph_max_depth, skin, eyes);
    const entity second = spawn_blueprint_head_in_realm(world, realm, byte3_single(12), nodegraph_max_depth, skin, eyes);
    zox_set_parent_non_fragment(world, first, realm);
    zox_set_parent_non_fragment(world, second, realm);
    zox_delete(first);
    zox_tst_check(zox_valid(second) && zox_valid(shape) && zox_get_parent(world, shape) == realm,
        "deleting one blueprint must leave the realm geometry and the other blueprint alive");
    zox_tst_check(zox_valid(disc), "the disposable realm must contain its Shape2 definitions");
    zox_delete(realm);
    zox_tst_check(!zox_valid(shape) && !zox_valid(disc) && !zox_valid(second),
        "deleting the realm must dispose of both dimensions of geometry and its blueprints");
}

static void zox_tst_realm_shapes_check(ecs* world) {
    const entity realm = local_realm;
    const entity cranium = child_named(world, realm, zox_id(Shape3), "cranium");
    const entity disc = child_named(world, realm, zox_id(Shape2), "disc");
    zox_tst_check(zox_valid(cranium) && zox_valid(disc) && zox_get_parent(world, cranium) == realm &&
        zox_get_parent(world, disc) == realm, "named Shape2 and Shape3 definitions must belong to the realm");

    const entity head = child_named(world, realm, zox_id(Shape3), "head");
    const entity chest = child_named(world, realm, zox_id(Shape3), "chest");
    zox_tst_check(shape3_contains(world, head, (float3) { 8, 12, 8 }) &&
        shape3_contains(world, chest, (float3) { 8, 13, 5 }), "realm composites must retain members added during deferred spawning");

    int graphs = 0, consumers = 0, shapes = 0;
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity graph = it.entities[i];
            shapes += zox_has(graph, Shape2) || zox_has(graph, Shape3);
            if (!zox_has(graph, ModelGraph) || !zox_has(graph, ZoxName) || !name_is(zox_getv(graph, ZoxName), "head")) {
                continue;
            }
            graphs++;
            const GraphStack* stack = zox_get(graph, GraphStack);
            for (int step = 0; cranium && stack && step < stack->count; step++) {
                const entity node = stack->steps[step].node;
                const entity pin = find_node_pin(world, node, zox_id(NodeInput), zox_id(PinShape));
                if (pin && zox_get_link(world, pin, ValueLink) == node && zox_get_link(world, node, Shape3InputLink) == cranium) {
                    consumers++;
                    break;
                }
            }
        }
    }
    zox_log("[tst] [metric] realm_shapes definitions [%i], head graphs [%i], shared cranium consumers [%i]", shapes, graphs, consumers);
    zox_tst_check(graphs >= 2 && consumers == graphs,
        "the realm library must exist before the [%i] head graphs are created, linked [%i]", graphs, consumers);
    zox_tst_realm_shapes_disposal(world);
}

void zox_tsts_zoxel_parts(ecs* world) {
    zox_tsts_clothes(world);
    zox_tst_add("realm_shapes", zox_tst_parts_ready, zox_tst_realm_shapes_check, 90);
    zox_tst_set_app("realm_shapes");
    zox_tst_add("chicken_head_views", zox_tst_chicken_head_views_ready, zox_tst_model_views_check, 60);
    zox_tst_set_setup("chicken_head_views", zox_tst_views_setup, 1);
    zox_tst_set_app("chicken_head_views");
}
