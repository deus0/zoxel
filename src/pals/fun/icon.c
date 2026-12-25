// A pal's icon: its own model by the model icon graph (meshing3/ins/vox_texture.c), its ball's colour glowing behind it
//  - a body of parts (a villager) waving, all of it (parts/fun/pose.c), there once it's been out or dressed: that model's the
//    icon's own; a body of one model by that

byte pal_has_icon(ecs* world, entity pal) {
    entity_array_d* icons = zox_linked_collect(world, PalIconOf, pal);
    const byte any = icons->size > 0;
    dispose_entity_array_d(icons);
    return any;
}

// begun if it has none and there's a model to draw, whether it has one then; the pal's own (TextureLink) once it's drawn
byte pal_icon(ecs* world, entity pal) {
    if (pal_has_icon(world, pal)) {
        return 1;
    }
    const entity posed = zox_is_linked_any(world, pal, SkeletonLink) ? spawn_body_posed(world, pal) : 0;
    const entity own = posed ? 0 : zox_get_link(world, pal, ModelLink);
    const entity model = posed ? posed : zox_valid(own) ? get_model_first(world, own) : 0;
    if (!zox_valid(model) || !(posed || zox_has(model, VoxelNode))) {
        return 0;
    }
    color glow = pal_ball_color(world, pal);
    glow.a = pal_icon_glow;
    const entity icon = spawn_model_icon(world, model, byte2_single(pal_icon_size), direction_front, glow);
    zox_add(icon, PalIcon);
    if (posed) {
        zox_set_parent(world, posed, icon);
    }
    zox_link(world, icon, PalIconOf, pal);
    return 1;
}
