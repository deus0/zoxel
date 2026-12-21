// tst: generate_uncounted, core ends a Generating at a count of 0 (src/_/fun/generate.c)
//  - bare entities, two steps' observers of the test's own (on its tag, TstGenerateKind) as two modules' would be
//  - each added at once and deferred (as a system adds it, merged after): none counted, Generating is gone; counted by
//    both, it stays with a count of 2 till each has ended; with no GenerateCounter (a texture, a model) it stays
//  - run: bash bsh/tst.sh generate_uncounted
zox_tag(TstGenerateKind);
zox_tag(TstGenerateA);
zox_tag(TstGenerateB);

static void zox_tst_generate_a_event(iter* it) {
    generate_steps_begin(it, zox_id(TstGenerateA));
}

static void zox_tst_generate_b_event(iter* it) {
    generate_steps_begin(it, zox_id(TstGenerateB));
}

static byte zox_tst_generate_uncounted_ready(ecs* world) {
    zoxd_tag(TstGenerateKind);
    zoxd_tag(TstGenerateA);
    zoxd_tag(TstGenerateB);
    zox_on_add(zox_tst_generate_a_event, [out] core.GenerateCounter, [none] TstGenerateKind, [none] core.Generating);
    zox_on_add(zox_tst_generate_b_event, [out] core.GenerateCounter, [none] TstGenerateKind, [none] core.Generating);
    return 1;
}

static void zox_tst_generate_uncounted_check(ecs* world) {
    for (byte deferred = 0; deferred < 2; deferred++) {
        const entity none = zox_new(), counted = zox_new(), plain = zox_new();
        zox_setv(none, GenerateCounter, 0);
        zox_setv(counted, GenerateCounter, 0);
        zox_add(counted, TstGenerateKind);
        const entity all[] = { none, counted, plain };
        if (deferred) {
            zox_defer_begin();
            for (byte i = 0; i < 3; i++) {
                zox_add(all[i], Generating);
            }
            zox_defer_end();
        } else {
            for (byte i = 0; i < 3; i++) {
                zox_add(all[i], Generating);
            }
        }
        zox_tst_check(!zox_has(none, Generating), "deferred [%i]: counted by no module, still Generating", deferred);
        zox_tst_check(zox_has(plain, Generating), "deferred [%i]: with no counter its Generating was ended", deferred);
        zox_tst_check(zox_has(counted, Generating) && zox_getv(counted, GenerateCounter) == 2,
            "deferred [%i]: counted by two, Generating [%i] at a count of [%i]", deferred, zox_has(counted, Generating),
            zox_getv(counted, GenerateCounter));
        generate_step_end(world, counted, zox_id(TstGenerateA), zox_getm(counted, GenerateCounter));
        zox_tst_check(zox_has(counted, Generating), "deferred [%i]: ended with a step left", deferred);
        generate_step_end(world, counted, zox_id(TstGenerateB), zox_getm(counted, GenerateCounter));
        zox_tst_check(!zox_has(counted, Generating), "deferred [%i]: still Generating with its steps ended", deferred);
        for (byte i = 0; i < 3; i++) {
            zox_delete(all[i]);
        }
    }
}
