// a body come near: its skeleton's bones made bodies (fun/bodies.c), gone far: posed again
void on_body_near(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        bone_bodies_add(world, get_skeleton(world, it->entities[i]));
    }
}

void on_body_far(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        bone_bodies_remove(world, get_skeleton(world, it->entities[i]));
    }
}

// died: its fall is its death (doc/design/physics.md Bodies), no animation: its skeleton limp, its body (unbalanced,
//  its movement locked) tipped back to fall by its physics
#define body_death_tip 5.0f    // radians a second, about its own x
void on_body_died(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity e = it->entities[i];
        body_limp(world, e, 1);
        if (zox_has(e, Omega3D)) {
            zox_setv(e, Omega3D, ((float3) { -body_death_tip, 0, 0 }));
        }
    }
}
