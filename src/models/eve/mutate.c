// a mutate node: its run's model's colours mutated by the model's seed (mutate_color), ColorMutation its range
void model_mutate_step(ecs* world, entity node, entity model) {
    if (!zox_has(model, ColorRGBs)) {
        return;
    }
    const float3 range = zox_getv(node, ColorMutation);
    const uint seed = seed_rand((uint) zox_getv(model, Seed) + 7177);
    const float turn = seed_rangef(seed, -range.x, range.x);
    const float tint = seed_rangef(seed + 1, 0, 360);
    ColorRGBs* colors = zox_getm(model, ColorRGBs);
    for (int j = 0; j < colors->length; j++) {
        colors->value[j] = mutate_color(colors->value[j], seed + 2 + j * 7919u, turn, tint, range);
    }
}
