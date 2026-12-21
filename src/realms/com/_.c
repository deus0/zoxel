zox_tag(Realm);
zox_tag(RealmLink);
zox_tag(RealmGeneratePending);   // a start while it generates, held till that is done (sys/_.c)

void zox_components_realms(ecs* world) {
    zoxd_tag(Realm);
    zoxd_nf_link(RealmLink);
    zoxd_tag(RealmGeneratePending);
}