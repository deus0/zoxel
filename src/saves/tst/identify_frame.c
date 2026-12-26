// tst: save_identify_frame, one that asks for its ID during a frame has it by that frame's end, whenever it asks
//  - asked by a worker, its tag landing at a merge (zox_tst_ask, for the journals' tests too): save_identify_system is off while
//    nobody asks, and has to be on by the end of that same frame. Again and again, still frames between
//  - one that asks disabled (a loaded character, not in yet) has its too, and one whose prefab asks (the player's character)
//  - run: bash bsh/tst.sh save_identify_frame (zox_cores=<n>: that many workers)
#define zox_tst_identify_asks 6
typedef struct { entity who, tag; } zox_tst_asked;
zoxc(TstAsk, zox_tst_asked);
static entity zox_tst_identify_who[zox_tst_identify_asks];
static entity zox_tst_identify_prefab;
static int zox_tst_identify_now, zox_tst_identify_missing, zox_tst_identify_on;

// an entity given a tag by a worker in the next frame's zoxp_update
static void zox_tst_ask(ecs* world, entity who, entity tag) {
    const entity e = zox_new();
    zox_setv(e, TstAsk, ((zox_tst_asked) { who, tag }));
}

void tst_ask_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TstAsk);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TstAsk, asked);
        zox_add_id(asked->value.who, asked->value.tag);
        zox_delete(e);
    }
    zox_sys_on_end();
} zoxd_system(tst_ask_system);

static byte zox_tst_identify_frame_ready(ecs* world) {
    // asked last frame, or a still frame after it
    if (zox_tst_identify_now) {
        const entity e = zox_tst_identify_who[(zox_tst_identify_now - 1) / 3];
        const ID* id = zox_get(e, ID);
        if (zox_tst_identify_now % 3 == 1) {
            zox_tst_identify_missing += !id || !id->value || zox_has(e, SaveIdentify);
        } else {
            zox_tst_identify_on += !zox_is_disabled(zox_id(save_identify_system));
        }
    }
    zox_tst_progress(zox_tst_identify_now);
    if (!zox_tst_identify_prefab) {
        zox_tst_identify_prefab = zox_new();
        zox_make_prefab(zox_tst_identify_prefab);
        zox_add(zox_tst_identify_prefab, SaveIdentify);
    }
    if (zox_tst_identify_now == zox_tst_identify_asks * 3) {
        return 1;
    }
    if (zox_tst_identify_now % 3 == 0) {
        const int i = zox_tst_identify_now / 3;
        const byte spawned = i % 3 == 2;
        const entity e = zox_tst_identify_who[i] = spawned ? zox_ins(world, zox_tst_identify_prefab) : zox_new();
        if (i % 2) {
            zox_disable(e);
        }
        if (!spawned) {
            zox_tst_ask(world, e, zox_id(SaveIdentify));
        }
    }
    zox_tst_identify_now++;
    return 0;
}

static void zox_tst_identify_frame_check(ecs* world) {
    zox_tst_check(!zox_tst_identify_missing, "[%i] of [%i] had no ID the frame they asked", zox_tst_identify_missing, zox_tst_identify_asks);
    zox_tst_check(!zox_tst_identify_on, "nobody asks, and its merge was there [%i] frames", zox_tst_identify_on);
    for (int i = 0; i < zox_tst_identify_asks; i++) {
        zox_delete(zox_tst_identify_who[i]);
    }
    zox_delete(zox_tst_identify_prefab);
}

static void zox_tsts_identify_frame(ecs* world) {
    zoxd(TstAsk);
    zox_system(
        tst_ask_system,
        zoxp_update,
        [in] saves.TstAsk
    );
    zox_tst_add("save_identify_frame", zox_tst_identify_frame_ready, zox_tst_identify_frame_check, 10);
    zox_tst_set_setup("save_identify_frame", NULL, 1);
}
