// each planted foot's ground over its body's feet (FootLift, bones/ik/sys/feet.c), as voxel terrain's collision_feet
#define poly_feet_most 0.35f    // metres up or down
static void poly_feet(ecs* world, entity e, collider_heights3 ground, float3 origin, float feet) {
    const entity skeleton = get_skeleton(world, e);
    if (!zox_valid(skeleton) || !zox_has(skeleton, PlantFeet)) {
        return;
    }
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    for (int i = 0; i < bones->length; i++) {
        const entity thigh = bones->value[i];
        if (zox_valid(thigh) && zox_has(thigh, FootLift) && zox_has(thigh, FootPlant)) {
            const float3 plant = float3_sub(zox_getv(thigh, FootPlant), origin);
            const float height = collider_height_at(ground.heights, ground.cells, ground.size, plant.x, plant.z) + origin.y;
            zox_getm(thigh, FootLift)->value = clampf(height - feet, -poly_feet_most, poly_feet_most);
        }
    }
}
