// manual test: zeland_rocks, the island's rocks picked up and put down by the action button, at a fixed step, on one
//  island (zox_tst_seed: another)
//  - its start has one of each size, all lying still on the ground they stand on (none sinks, none creeps down its slope)
//  - by each in turn, the button pressed (the touch one: the same action as the mouse's and the gamepad's): the pebble and the
//    boulder come up in its hands and are carried as it walks, pressed again they lie on the ground; the heavy one stays down
//  - run: zox_tst_game=zeland bash bsh/tst.sh zeland_rocks (--record to watch); pictures zeland_rock_0.bmp to 2
typedef struct {
    float crept;        // metres it moved lying there
    float sunk;         // its lowest corner in the ground
    float lifted;       // metres its lowest corner is over the ground in its hands (less facing up a slope)
    float carried;      // metres it went as it walked
    float down;         // metres its lowest corner is over the ground, put down
    byte held, after;
} zox_tst_zeland_rock;
static zox_tst_zeland_rock zox_tst_zeland_rocks[zeland_rock_sizes];
static entity zox_tst_zeland_rock_ones[zeland_rock_sizes];
static int zox_tst_zeland_rock_now = -1, zox_tst_zeland_rock_frame = 0;
static float3 zox_tst_zeland_rock_from;
static int zox_tst_zeland_rocks_count = 0;
static double zox_tst_zeland_rocks_ms = 0;     // a frame of them all pushing each other

static entity zox_tst_zeland_rock_find(ecs* world, int size, float3 at) {
    entity found = 0;
    float nearest = 12;
    zox_each_begin(Loose3D);
        const float half = zox_getv(e, Bounds3D).x, off = float3_distance(zox_getv(e, Position3D), at);
        if (half >= zeland_rock_size[size].x - 0.001f && half <= zeland_rock_size[size].y + 0.001f && off < nearest) {
            nearest = off;
            found = e;
        }
    zox_each_end();
    return found;
}

// its lowest corner over the ground
static float zox_tst_zeland_rock_over(ecs* world, entity e) {
    const entity terrain = zox_get_link(world, e, TerrainLink);
    collider_heights3 ground;
    poly_ground(world, terrain, &ground);
    const obb box = obb_new(float3_sub(zox_getv(e, Position3D), zox_getv(terrain, Position3D)), zox_getv(e, Rotation3D), zox_getv(e, Bounds3D));
    float least = 1e9f;
    for (int k = 0; k < 8; k++) {
        const float3 corner = float3_add(box.centre, obb_corner(&box, k));
        least = fminf(least, corner.y - collider_height_at(ground.heights, ground.cells, ground.size, corner.x, corner.z));
    }
    return least;
}

// moved right beside it, an arm off, on the ground there and facing it
static void zox_tst_zeland_rock_stand(ecs* world, entity character, entity rock) {
    const entity terrain = zox_get_link(world, rock, TerrainLink);
    const float3 origin = zox_getv(terrain, Position3D), at = zox_getv(rock, Position3D);
    collider_heights3 ground;
    poly_ground(world, terrain, &ground);
    const obb box = obb_new(at, zox_getv(rock, Rotation3D), zox_getv(rock, Bounds3D));
    float3 place = { at.x, 0, at.z + obb_reach(&box, float3_forward) + 0.3f };
    place.y = origin.y + collider_height_at(ground.heights, ground.cells, ground.size, place.x - origin.x, place.z - origin.z) + 0.52f;
    zox_setv(character, Position3D, place);
    zox_setv(character, Velocity3D, float3_zero);
    zox_setv(character, Rotation3D, quaternion_from_axis_angle(float3_up, (float) M_PI));
}

static byte zox_tst_zeland_rocks_ready(ecs* world) {
    if (!getenv("zox_tst_seed")) {
        putenv("zox_tst_seed=666");     // the same island each run (huds/eve/new_game.c)
    }
    zox_tst_step(1.0 / 60);
    zox_tst_waiting = "the game to play, its character on the ground";
    if (!zox_tst_zeland_boot_ready(world)) {
        return 0;
    }
    const entity player = zox_players[0], character = zox_get_link(world, player, CharacterLink);
    if (!zox_valid(character) || !zox_getv(character, Grounded)) {
        return 0;
    }
    const int f = ++zox_tst_zeland_rock_frame;
    zox_tst_progress((zox_tst_zeland_rock_now + 2) * 10000 + f);
    if (zox_tst_zeland_rock_now < 0) {
        zox_tst_waiting = "the rocks to lie";
        for (int i = 0; i < zeland_rock_sizes && f == 60; i++) {
            zox_tst_zeland_rock_ones[i] = zox_tst_zeland_rock_find(world, i, zox_getv(character, Position3D));
        }
        if (f == 30) {
            const double from = get_time_ms();
            zox_run(world, zox_id(loose_near_system));
            zox_run(world, zox_id(loose3_system));
            zox_tst_zeland_rocks_ms = get_time_ms() - from;
            zox_each_begin(Loose3D);
                zox_tst_zeland_rocks_count++;
            zox_each_end();
        }
        if (f < 60) {
            return 0;
        }
        for (int i = 0; i < zeland_rock_sizes; i++) {
            const entity rock = zox_tst_zeland_rock_ones[i];
            if (!zox_valid(rock)) {
                return 1;
            }
            static float3 from[zeland_rock_sizes];
            from[i] = f == 60 ? zox_getv(rock, Position3D) : from[i];
            zox_tst_zeland_rocks[i].crept = float3_distance(from[i], zox_getv(rock, Position3D));
            zox_tst_zeland_rocks[i].sunk = fmaxf(zox_tst_zeland_rocks[i].sunk, -zox_tst_zeland_rock_over(world, rock));
        }
        if (f == 240) {
            zox_tst_zeland_rock_now = zox_tst_zeland_rock_frame = 0;
        }
        return 0;
    }
    const int now = zox_tst_zeland_rock_now;
    if (now == zeland_rock_sizes) {
        return !zox_screenshot_request[0];
    }
    zox_tst_waiting = "a rock picked up and put down";
    zox_tst_zeland_rock* m = &zox_tst_zeland_rocks[now];
    const entity rock = zox_tst_zeland_rock_ones[now];
    const float3 at = zox_getv(rock, Position3D);
    if (f == 1) {
        zox_tst_zeland_rock_stand(world, character, rock);
    } else if (f == 40) {
        zox_tst_zeland_rock_from = at;
        button_event_attack(world, (ClickEventData) { .clicker = player });
    } else if (f == 160) {
        m->held = body_holds(world, character, rock);
        m->lifted = zox_tst_zeland_rock_over(world, rock);
        zox_tst_zeland_rock_from = at;
        char file[32];
        snprintf(file, sizeof(file), "zeland_rock_%i.bmp", now);
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(file));
    } else if (f == 260) {
        m->carried = float3_length(physics3_flatten(float3_sub(at, zox_tst_zeland_rock_from), float3_up));
        button_event_attack(world, (ClickEventData) { .clicker = player });
    } else if (f == 380) {
        m->down = zox_tst_zeland_rock_over(world, rock);
        m->after = body_holds(world, character, rock);
        zox_tst_zeland_rock_now++;
        zox_tst_zeland_rock_frame = 0;
    }
    zox_tst_zw_hold_w(world, f > 170 && f < 230);
    return 0;
}

static void zox_tst_zeland_rocks_check(ecs* world) {
    zox_log("[tst] [metric] zeland_rocks [%i] on the island, [%.3f] ms a frame", zox_tst_zeland_rocks_count, zox_tst_zeland_rocks_ms);
    for (int i = 0; i < zeland_rock_sizes; i++) {
        const zox_tst_zeland_rock* m = &zox_tst_zeland_rocks[i];
        zox_tst_check(zox_valid(zox_tst_zeland_rock_ones[i]), "no rock of size [%i] by the start", i);
        if (!zox_valid(zox_tst_zeland_rock_ones[i])) {
            continue;
        }
        zox_log("[tst] [metric] zeland_rocks size [%i] mass [%.2f]: crept [%.4f] sunk [%.4f], held [%i] lifted [%.3f] carried [%.3f], put down [%.4f] over the ground, held after [%i]",
            i, zox_getv(zox_tst_zeland_rock_ones[i], Mass), m->crept, m->sunk, m->held, m->lifted, m->carried, m->down, m->after);
        zox_tst_check(m->crept < 0.01f && m->sunk < 0.02f, "rock [%i] lying crept [%.4f], sunk [%.4f]", i, m->crept, m->sunk);
        if (i < zeland_rock_sizes - 1) {
            zox_tst_check(m->held && m->lifted > 0.01f && m->carried > 0.5f, "rock [%i] held [%i], lifted [%.3f], carried [%.3f]", i, m->held, m->lifted, m->carried);
        } else {
            zox_tst_check(m->lifted < 0.01f, "the heavy rock was lifted [%.3f]", m->lifted);
        }
        zox_tst_check(!m->after && fabsf(m->down) < 0.03f, "rock [%i] put down is held [%i], [%.4f] over the ground", i, m->after, m->down);
    }
    const uint errors = zox_log_errors_count - zox_tst_errors_start;
    zox_tst_check(errors == 0, "[%u] errors logged", errors);
}

static void zox_tsts_zeland_rocks(void) {
    zox_tst_add("zeland_rocks", zox_tst_zeland_rocks_ready, zox_tst_zeland_rocks_check, 60);
    zox_tst_set_manual("zeland_rocks");
}
