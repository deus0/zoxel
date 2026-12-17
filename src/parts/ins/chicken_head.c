// The detail region is the head of chicken.vox, including the neck and excluding the feet.
entity spawn_blueprint_chicken_head(ecs* world, entity parent, entity head, entity chicken) {
    const entity guide = parent ? child_named(world, parent, zox_id(Shape3), "head") : 0;
    return spawn_model_nodegraph_wfc2_guided(world, parent, "chicken_head", head, chicken, wfc2_shaped,
        wfc_rule_air_border | wfc_rule_features | wfc_rule_one_piece | wfc_rule_target_volume,
        (byte3) { 1, 7, 0 }, (byte3) { 8, 11, 12 }, guide);
}
