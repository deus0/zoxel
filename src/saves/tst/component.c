zoxc_byte(SaveTestByte);
zoxc_sbyte(SaveTestSbyte);
zoxc_ushort(SaveTestUshort);
zoxc_int(SaveTestInt);
zoxc_uint(SaveTestUint);
zoxc_lint(SaveTestLint);
zoxc_ulong(SaveTestUlong);
zoxc_float(SaveTestFloat);
zoxc_double(SaveTestDouble);
zoxc_int(SaveTestUntagged);
zoxc_byte4(SaveTestVector);
zoxc_entity(SaveTestReference);
zox_tag(SaveTestTag);

static void zox_tst_save_components_check(ecs* world) {
    const entity source = zox_new();
    const entity target = zox_new();
    // Exercise unaligned caller buffers and a destination with no components yet.
    byte bytes[sizeof(ulong) + sizeof(double) + 1];
    byte* buffer = bytes + 1;
#define check_saved_scalar(T, expected) \
    zox_setv(source, T, expected); \
    const size_t size_##T = save_component(world, source, zox_id(T), buffer, sizeof(bytes) - 1); \
    zox_tst_check(size_##T == sizeof(T), #T " wrote the wrong number of bytes"); \
    zox_tst_check(load_component(world, target, zox_id(T), buffer, size_##T), #T " failed to load"); \
    zox_tst_check(zox_has(target, T) && zox_getv(target, T) == (expected), #T " did not round trip")
    check_saved_scalar(SaveTestByte, 255);
    check_saved_scalar(SaveTestSbyte, -91);
    check_saved_scalar(SaveTestUshort, 60001);
    check_saved_scalar(SaveTestInt, -123456);
    check_saved_scalar(SaveTestUint, 4000000001u);
    check_saved_scalar(SaveTestLint, -5000000001ll);
    check_saved_scalar(SaveTestUlong, 10000000001ull);
    check_saved_scalar(SaveTestFloat, -1.25f);
    check_saved_scalar(SaveTestDouble, 0.125);
#undef check_saved_scalar

    zox_setv(source, SaveTestUntagged, 99);
    zox_add(source, Saved);
    zox_add(target, Saved);
    zox_setv(source, SaveTestReference, target);
    zox_setv(source, SaveTestVector, ((byte4) { 1, 2, 3, 4 }));
    zox_add(source, SaveTestTag);
    const entity excluded[] = {
        zox_id(SaveTestUntagged), zox_id(SaveTestVector), zox_id(SaveTestReference), zox_id(SaveTestTag)
    };
    for (size_t i = 0; i < sizeof(excluded) / sizeof(excluded[0]); i++) {
        memset(buffer, 0xA5, sizeof(bytes) - 1);
        zox_tst_check(!save_component(world, source, excluded[i], buffer, sizeof(bytes) - 1) &&
            buffer[0] == 0xA5, "untagged or unsupported component was written");
        const size_t size = zox_component_size(world, excluded[i]);
        zox_tst_check(!load_component(world, target, excluded[i], buffer, size) &&
            !zox_has_id(target, excluded[i]), "untagged or unsupported component was loaded");
    }

    const entity component = zox_id(SaveTestInt);
    zox_setv(source, SaveTestInt, 17);
    const size_t size = save_component(world, source, component, buffer, sizeof(bytes) - 1);
    zox_tst_check(size == sizeof(SaveTestInt), "could not prepare a scalar payload");
    zox_tst_check(!load_component(world, target, component, buffer, sizeof(SaveTestInt) - 1),
        "truncated scalar payload was accepted");
    zox_tst_check(!load_component(world, target, component, buffer, sizeof(SaveTestInt) + 1),
        "oversized scalar payload was accepted");
    zox_tst_check(!load_component(world, target, component, NULL, sizeof(SaveTestInt)),
        "missing scalar payload was accepted");
    zox_tst_check(!load_component(world, target, UINT64_MAX, buffer, sizeof(SaveTestInt)),
        "invalid component id was accepted");
    zox_tst_check(zox_getv(target, SaveTestInt) == -123456, "malformed data replaced the last good value");
    buffer[0] = 0xA5;
    zox_tst_check(!save_component(world, source, component, buffer, sizeof(SaveTestInt) - 1) &&
        buffer[0] == 0xA5, "short output buffer was modified");
    zox_remove(source, SaveTestInt);
    zox_tst_check(!save_component(world, source, component, buffer, sizeof(bytes) - 1),
        "absent scalar was written");
    zox_setv(source, ID, 0);
    const ID unassigned = { 0 };
    zox_tst_check(!save_component(world, source, zox_id(ID), buffer, sizeof(bytes) - 1) &&
        !load_component(world, target, zox_id(ID), (const byte*) &unassigned, sizeof(unassigned)) &&
        !zox_has(target, ID), "an unassigned ID was serialized or restored");
    const ulong identity = 0xfedcba9876543210ull;
    zox_tst_check(restore_entity_id(world, source, identity), "could not assign the 64-bit identity fixture");
    const size_t identity_size = save_component(world, source, zox_id(ID), buffer, sizeof(bytes) - 1);
    zox_tst_check(identity_size == sizeof(ulong) &&
        !load_component(world, target, zox_id(ID), buffer, identity_size) && !zox_has(target, ID),
        "loading a duplicate identity was allowed or the payload size was wrong");
    zox_delete(source);
    zox_tst_check(load_component(world, target, zox_id(ID), buffer, identity_size) &&
        resolve_entity_id(world, identity) == target, "64-bit identity did not round trip");
    zox_delete(target);
}

static void zox_tst_save_components_register(ecs* world) {
    zoxd_byte(SaveTestByte);
    zoxd_sbyte(SaveTestSbyte);
    zoxd_ushort(SaveTestUshort);
    zoxd_int(SaveTestInt);
    zoxd_uint(SaveTestUint);
    zoxd_lint(SaveTestLint);
    zoxd_ulong(SaveTestUlong);
    zoxd_float(SaveTestFloat);
    zoxd_double(SaveTestDouble);
    zoxd_int(SaveTestUntagged);
    zoxd_byte4(SaveTestVector);
    zoxd_entity(SaveTestReference);
    zoxd_tag(SaveTestTag);
    const entity marked[] = {
        zox_id(SaveTestByte), zox_id(SaveTestSbyte), zox_id(SaveTestUshort),
        zox_id(SaveTestInt), zox_id(SaveTestUint), zox_id(SaveTestLint), zox_id(SaveTestUlong),
        zox_id(SaveTestFloat), zox_id(SaveTestDouble),
        zox_id(SaveTestVector), zox_id(SaveTestReference), zox_id(SaveTestTag)
    };
    for (size_t i = 0; i < sizeof(marked) / sizeof(marked[0]); i++) {
        zox_add(marked[i], Saved);
    }
    zox_tst_add("save_components", zox_tst_save_roundtrip_ready, zox_tst_save_components_check, 30);
}
