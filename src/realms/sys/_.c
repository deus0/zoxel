// a start held while its realm generated (RealmGeneratePending) starts it again once that's done
void realm_generate_pending_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (zox_has(e, Generating)) {
            continue;
        }
        zox_remove(e, RealmGeneratePending);
        zox_add(e, Generating);
    }
    zox_sys_on_end();
} zoxd_system(realm_generate_pending_system);

void zox_systems_realms(ecs* world) {
    zox_system(
        realm_generate_pending_system,
        zoxp_update,
        [none] realms.Realm,
        [none] realms.RealmGeneratePending
    );
}
