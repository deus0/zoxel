// tst: bite_hitch, a long frame (a hitch) doesn't skip a swing's marks (bones/sys/swing_mark.c): each fires once, in
//  order (they were found from the frame's delta, capped: a hitch skipped bites and hits, a skipped first bite ate
//  nothing)
//  - the bare headed skeleton fixture (characters/tst/punch_motion.c), an eat swing at a controlled time with every
//    bite past; running the mark system once a mark proves each fires once, and no further
//  - run: bash bsh/tst.sh bite_hitch
byte zox_tst_bite_hitch_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_bite_hitch_check(ecs* world) {
    zox_tst_arm_skeleton_spawn(world, 0);
    const uint from = zox_eat_bites;
    const double previous_time = zox_current_time;
    skeleton_swing_begin(world, zox_tst_arm_owner, 0, 1.0, 1, zox_swing_eat, float3_zero);
    zox_current_time = 1.95;
    const byte bites = swings[zox_swing_eat].marks_count;
    for (byte i = 0; i < bites + 1; i++) {
        zox_run(world, zox_id(swing_mark_system));
    }
    zox_current_time = previous_time;
    const uint chewed = zox_eat_bites - from;
    zox_log("[tst] bite_hitch: chewed [%u] of [%i] bites after a hitch", chewed, bites);
    zox_tst_check(chewed == bites, "chewed [%u] of [%i] bites after a hitch", chewed, bites);
}

void zox_tsts_bite_hitch(ecs* world) {
    zox_tst_add("bite_hitch", zox_tst_bite_hitch_ready, zox_tst_bite_hitch_check, 10);
    zox_tst_set_setup("bite_hitch", NULL, 1);
}
