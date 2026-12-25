// a model's icon: vox from its side face, shaded and outlined, a glow behind it (its alpha its strength, 0 none), by
//  the model icon graph (pre/model_icon.c); drawn once its model is made (texture_stack_system waits on its Generating)
entity spawn_model_icon(ecs* world, entity vox, byte2 size, byte face, color glow) {
    const entity texture = spawn_texture(world, prefab_model_icon, byte2_to_int2(size));
    char name[128];
    snprintf(name, sizeof(name), "texture_%s", zox_getn(vox));
    zox_set_unique_name(texture, name);
    zox_setv(texture, VoxBakeSide, face);
    zox_setv(texture, GlowColor, glow);
    zox_set_link(world, texture, ModelLink, vox);
    return texture;
}

entity spawn_texture_from_vox(ecs* world, entity vox, byte2 size, byte face) {
    return spawn_model_icon(world, vox, size, face, color_clear);
}
