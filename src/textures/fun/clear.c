void clear_texture_data(ecs *world, const entity e) {
    if (!zox_valid(e) || !zox_has(e, TextureData)) {
        return;
    }
    TextureData* old = zox_getm(e, TextureData);
    if (old->value) {
        dispose_TextureData(old);
    }
}
