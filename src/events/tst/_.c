// events: delay_event and delay_event2 (a function called later with its inputs), headless
//  - delayed_events: a call of one input and one of two, each after 0.05s, each called once with its own inputs, and
//    their event entities gone after; a call of 60s isn't made
//  - run: bash bsh/tst.sh delayed_events
static entity zox_tst_delay_inputs[3];
static entity zox_tst_delay_events[3];
static int zox_tst_delay_calls[3];
static entity zox_tst_delay_got[3][2];
static int zox_tst_delay_frames = 0;

static void zox_tst_delay_one(ecs* world, entity e1) {
    (void) world;
    const int i = e1 == zox_tst_delay_inputs[0] ? 0 : 2;
    zox_tst_delay_calls[i]++;
    zox_tst_delay_got[i][0] = e1;
}

static void zox_tst_delay_two(ecs* world, entity e1, entity e2) {
    (void) world;
    zox_tst_delay_calls[1]++;
    zox_tst_delay_got[1][0] = e1;
    zox_tst_delay_got[1][1] = e2;
}

static byte zox_tst_delayed_events_ready(ecs* world) {
    zox_tst_waiting = "both short delays to be called";
    if (!zox_tst_delay_inputs[0]) {
        for (int i = 0; i < 3; i++) {
            zox_tst_delay_inputs[i] = zox_new();
        }
        zox_tst_delay_events[0] = delay_event(world, zox_tst_delay_one, zox_tst_delay_inputs[0], 0.05);
        zox_tst_delay_events[1] = delay_event2(world, zox_tst_delay_two, zox_tst_delay_inputs[1],
            zox_tst_delay_inputs[2], 0.05);
        zox_tst_delay_events[2] = delay_event(world, zox_tst_delay_one, zox_tst_delay_inputs[2], 60);
        return 0;
    }
    zox_tst_delay_frames++;
    // progress: the calls made, else the short delays counting down
    zox_tst_progress(zox_tst_delay_calls[0] + zox_tst_delay_calls[1] - (zox_alive(zox_tst_delay_events[0]) ?
        zox_getv(zox_tst_delay_events[0], EventTime) : 0));
    // some frames past both calls, so one made twice would show
    static int called_at = 0;
    if (!called_at && zox_tst_delay_calls[0] && zox_tst_delay_calls[1]) {
        called_at = zox_tst_delay_frames;
    }
    return called_at && zox_tst_delay_frames >= called_at + 5;
}

static void zox_tst_delayed_events_check(ecs* world) {
    zox_tst_check(zox_tst_delay_calls[0] == 1, "the one input call was made [%i] times, not once", zox_tst_delay_calls[0]);
    zox_tst_check(zox_tst_delay_calls[1] == 1, "the two input call was made [%i] times, not once", zox_tst_delay_calls[1]);
    zox_tst_check(zox_tst_delay_got[1][0] == zox_tst_delay_inputs[1] && zox_tst_delay_got[1][1] == zox_tst_delay_inputs[2],
        "the two input call got its inputs swapped or lost");
    zox_tst_check(zox_tst_delay_calls[2] == 0, "the 60s call was made after [%i] frames", zox_tst_delay_frames);
    zox_tst_check(zox_tst_delay_frames > 1, "the 0.05s calls were made the frame they were queued");
    zox_tst_check(!zox_alive(zox_tst_delay_events[0]) && !zox_alive(zox_tst_delay_events[1]),
        "a called event's entity wasn't deleted");
    zox_tst_check(zox_alive(zox_tst_delay_events[2]), "the 60s event's entity was deleted before its call");
    zox_delete(zox_tst_delay_events[2]);
    for (int i = 0; i < 3; i++) {
        zox_delete(zox_tst_delay_inputs[i]);
    }
}

void zox_tsts_events() {
    zox_tst_add("delayed_events", zox_tst_delayed_events_ready, zox_tst_delayed_events_check, 10);
    zox_tst_set_setup("delayed_events", NULL, 1);
}
