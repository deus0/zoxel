void swap_textures(ecs *world, entity e1, entity e2) {
    TextureData* texture_a = zox_getm(e1, TextureData);
    TextureSize* texture_size_a = zox_getm(e1, TextureSize);
    TextureData* texture_b = zox_getm(e2, TextureData);
    TextureSize* texture_size_b = zox_getm(e2, TextureSize);
    const TextureData temp_data = (TextureData) { texture_a->length, texture_a->value };
    texture_a->value = texture_b->value;
    texture_a->length = texture_b->length;
    texture_b->value = temp_data.value;
    texture_b->length = temp_data.length;
    const int2 temp_size = texture_size_a->value;
    texture_size_a->value = texture_size_b->value;
    texture_size_b->value = temp_size;
    zox_add(e1, TextureDirty);
    zox_add(e2, TextureDirty);
}
