// game tests of parts: they play the game (the player, controllers/tst)
#include "clothes_skin.c"
#include "clothes.c"
#include "chicken_head.c"

// every head graph of the realm fits the realm's own cranium: a link to it from one of its steps
static void zox_tst_realm_heads_check(ecs* world, entity realm) {
    const entity cranium = child_named(world, realm, zox_id(Shape3), "cranium");
    int graphs = 0, consumers = 0;
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity graph = it.entities[i];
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
    zox_log("[tst] [metric] head graphs [%i], shared cranium consumers [%i]", graphs, consumers);
    zox_tst_check(graphs >= 2 && consumers == graphs,
        "the realm library must exist before the [%i] head graphs are created, linked [%i]", graphs, consumers);
}

// tst: realm_shapes, zoxel's Shape2 and Shape3 definitions belong to their realm, shared by its head graphs
//  - a bare realm with the library and two head graphs, no game: the same head check on a generated realm is in
//    tst realm_models (its library made before its heads)
//  - a head deleted leaves the library and the other head, the realm deleted takes them all
static entity zox_tst_shapes_bare_realm, zox_tst_shapes_heads[2];

static byte zox_tst_realm_shapes_ready(ecs* world) {
    if (!zox_tst_shapes_bare_realm) {
        const entity realm = zox_new();
        zox_add(realm, Realm);
        spawn_realm_shapes(world, realm);
        const color skin = { 174, 121, 94, 255 }, eyes = { 30, 30, 30, 255 };
        for (int i = 0; i < 2; i++) {
            const entity head = spawn_blueprint_head_in_realm(world, realm, byte3_single(16 - i * 4), nodegraph_max_depth, skin, eyes, (color) { 0 });
            set_ZoxName(world, head, "head");
            zox_set_parent_non_fragment(world, head, realm);
            zox_add(head, GraphStack);      // as its first run does (model_graph_run)
            zox_tst_shapes_heads[i] = head;
        }
        zox_tst_shapes_bare_realm = realm;
        return 0;
    }
    for (int i = 0; i < 2; i++) {
        graph_stack(world, zox_tst_shapes_heads[i]);     // its steps in order, as its first run does
    }
    return 1;
}

static void zox_tst_realm_shapes_check(ecs* world) {
    const entity realm = zox_tst_shapes_bare_realm;
    const entity cranium = child_named(world, realm, zox_id(Shape3), "cranium");
    const entity disc = child_named(world, realm, zox_id(Shape2), "disc");
    zox_tst_check(zox_valid(cranium) && zox_valid(disc) && zox_get_parent(world, cranium) == realm &&
        zox_get_parent(world, disc) == realm, "named Shape2 and Shape3 definitions must belong to the realm");
    const entity head = child_named(world, realm, zox_id(Shape3), "head");
    const entity chest = child_named(world, realm, zox_id(Shape3), "chest");
    zox_tst_check(shape3_contains(world, head, (float3) { 8, 12, 8 }) &&
        shape3_contains(world, chest, (float3) { 8, 13, 5 }), "realm composites must retain members added during deferred spawning");
    zox_tst_realm_heads_check(world, realm);
    zox_delete(zox_tst_shapes_heads[0]);
    zox_tst_check(zox_valid(zox_tst_shapes_heads[1]) && zox_valid(cranium) && zox_get_parent(world, cranium) == realm &&
        zox_valid(disc), "deleting one blueprint must leave the realm geometry and the other blueprint alive");
    zox_delete(realm);
    zox_tst_check(!zox_valid(cranium) && !zox_valid(disc) && !zox_valid(zox_tst_shapes_heads[1]),
        "deleting the realm must dispose of both dimensions of geometry and its blueprints");
}

void zox_tsts_zoxel_parts(ecs* world) {
    zox_tsts_clothes(world);
    zox_tst_add("realm_shapes", zox_tst_realm_shapes_ready, zox_tst_realm_shapes_check, 10);
    zox_tst_set_setup("realm_shapes", NULL, 1);
    zox_tst_add("chicken_head_views", zox_tst_chicken_head_views_ready, zox_tst_model_views_check, 60);
    zox_tst_set_setup("chicken_head_views", zox_tst_views_setup, 1);
    zox_tst_set_app("chicken_head_views");
}
