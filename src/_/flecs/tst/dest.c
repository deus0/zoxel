// tst: dest_cleanup, the cleanup a resource owning component gets (zoxd_dest, flecs/mcr/dest.c): its on_destroyed_
//  observer frees the handle exactly once, when
//      - the component is removed
//      - its entity is deleted
//      - its entity is disabled, then deleted (a hidden mesh's buffers leaked when disabled ones were skipped)
//  - and never when the entity only changes table (a tag added): the old dtor hooks (zoxd_dest_old) were dropped
//    for observers after the gpu links leaked
//  - run: bash bsh/tst.sh dest_cleanup
zoxc(TstHandle, int);
zox_tag(TstMoved);

#define zox_tst_dest_handles 5
int zox_tst_dest_freed[zox_tst_dest_handles];    // times each handle (its value) was freed
int zox_tst_dest_stage = 0;
entity zox_tst_dest_e[zox_tst_dest_handles];

void on_destroyed_TstHandle(iter* it) {
    zox_sys_begin();
    zox_sys_out(TstHandle);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(TstHandle, handle);
        if (handle->value > 0 && handle->value < zox_tst_dest_handles) {
            zox_tst_dest_freed[handle->value]++;
        }
        handle->value = 0;
    }
}

void zox_components_tst_dest(ecs* world) {
    zoxd_dest(TstHandle);
    zoxd_tag(TstMoved);
}

byte zox_tst_dest_cleanup_ready(ecs* world) {
    zox_tst_waiting = "the handles freed";
    if (zox_tst_dest_stage == 0) {
        // handles 1 to 4: 1 removed, 2 deleted, 3 disabled then deleted, 4 only moved table
        for (int i = 1; i < zox_tst_dest_handles; i++) {
            const entity e = zox_new();
            zox_setv(e, TstHandle, i);
            zox_tst_dest_e[i] = e;
        }
        zox_tst_dest_stage = 1;
        return 0;
    }
    if (zox_tst_dest_stage == 1) {
        zox_remove(zox_tst_dest_e[1], TstHandle);
        zox_delete(zox_tst_dest_e[2]);
        zox_disable(zox_tst_dest_e[3]);
        zox_add(zox_tst_dest_e[4], TstMoved);
        zox_tst_dest_stage = 2;
        return 0;
    }
    if (zox_tst_dest_stage == 2) {
        zox_delete(zox_tst_dest_e[3]);
        zox_tst_dest_stage = 3;
        return 0;
    }
    // a frame for the deferred removes and deletes to merge
    return zox_tst_dest_stage++ >= 4;
}

void zox_tst_dest_cleanup_check(ecs* world) {
    zox_tst_check(zox_tst_dest_freed[1] == 1, "a removed handle was freed [%i] times, not once", zox_tst_dest_freed[1]);
    zox_tst_check(zox_tst_dest_freed[2] == 1, "a deleted entity's handle was freed [%i] times, not once",
        zox_tst_dest_freed[2]);
    zox_tst_check(zox_tst_dest_freed[3] == 1, "a disabled entity's handle was freed [%i] times when it was deleted, not once",
        zox_tst_dest_freed[3]);
    zox_tst_check(zox_tst_dest_freed[4] == 0, "a handle was freed [%i] times when its entity only changed table",
        zox_tst_dest_freed[4]);
    zox_tst_check(zox_valid(zox_tst_dest_e[4]) && zox_getv(zox_tst_dest_e[4], TstHandle) == 4,
        "the moved entity's handle changed, [%i]", zox_valid(zox_tst_dest_e[4]) ? zox_getv(zox_tst_dest_e[4], TstHandle) : -1);
    zox_delete(zox_tst_dest_e[4]);
}
