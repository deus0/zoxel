entity spawn_texture_dirt(ecs *world, entity p, lint seed, color fill_color) {
    zox_instance(p);
    zox_name("texture");
    zox_set(e, Seed, { seed });
    zox_set(e, FillColor, { fill_color });
    set_texture_graph(world, e, texture_mode == zox_texture_mode_graybox ? texture_graph_graybox :
        texture_mode == zox_texture_mode_flat ? texture_graph_fill : texture_graph_noise);
    return e;
}
