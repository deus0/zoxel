// a wfc node: its run's model's wfc started (model_wfc_system, on the model, worker threads), its run waits for it
void model_wfc_step(ecs* world, entity model) {
    zox_add(model, GenerateWfc);
}
