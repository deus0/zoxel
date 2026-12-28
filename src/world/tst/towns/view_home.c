// tst: view_home, shots of each home type (towns/fun/home.c, home_types) and a town from above, to see the mix
//  - per type, its home nearest the player: <type>_outside at its front left corner (its door, left windows), <type>_inside at its bed,
//    table and lamp, and for a two level type <type>_stairs up its stairs and <type>_upstairs at its upper lamp; then
//    town, the town with the most homes of theirs, from above; then per facing (0 to 3) a two level home's stairs from
//    their side, f<facing>_stair_block its first step close, f<facing>_stair_flight the flight
//  - its nearest elder's house (home_types' elder), by day and by night: elder_square from over its town's square, elder_front
//    from the ground there, elder_hall inside its door
//  - at noon (its realm's clock held there); an inside view logs the light by its left window (outside, in it, the floor
//    beside it, the room's middle)
//  - each to tst/<dir>/home/<shot>.bmp, once the terrain round the freed camera settles; a type with no home near is
//    skipped (logged)
//  - run: bash bsh/tst.sh view_home; a tool (zox_tst_set_tool), in no suite
#define zox_tst_vh_views_count 4    // a type's views, then the stairs' side views
#define zox_tst_vh_elder_views 3
#define zox_tst_vh_shots_max (home_types_count * zox_tst_vh_views_count + 1 + 8 + zox_tst_vh_elder_views * 2)
const char* zox_tst_vh_view_names[zox_tst_vh_views_count + 2 + zox_tst_vh_elder_views] = { "outside", "inside", "stairs", "upstairs", "stair_block",
    "stair_flight",
    "square", "front", "hall" };
// each view's eye and target in the home's frame (x across, y up from its floor, z out of its front): x and z its half
//  size times the first plus the second in blocks, y blocks
const float zox_tst_vh_views[zox_tst_vh_views_count + 2 + zox_tst_vh_elder_views][2][3][2] = {
    { { { -1, -8 }, { 10, 0 }, { 1, 8 } }, { { 0, 0 }, { 4, 0 }, { 0, 0 } } },
    { { { 1, -1.5f }, { 3.6f, 0 }, { 0, 0 } }, { { -1, 1 }, { 2.4f, 0 }, { -1, 1.5f } } },
    { { { 1, -3.5f }, { 3.6f, 0 }, { 1, -1 } }, { { 1, -1 }, { 5.5f, 0 }, { 1, -4 } } },
    { { { -1, 1.5f }, { 7.8f, 0 }, { 1, -1.5f } }, { { -1, 1 }, { 6.8f, 0 }, { -1, 1.2f } } },
    { { { 1, -3.3f }, { 3.3f, 0 }, { 1, -1 } }, { { 1, -1 }, { 2.5f, 0 }, { 1, -1 } } },
    { { { 1, -5 }, { 4, 0 }, { 1, -2.5f } }, { { 1, -1 }, { 3.6f, 0 }, { 1, -2.5f } } },
    { { { 0, -7 }, { 6, 0 }, { 1, 13 } }, { { 0, 0 }, { 6, 0 }, { 1, 0 } } },
    { { { 0, 4 }, { 1.5f, 0 }, { 1, 11 } }, { { 0, 0 }, { 7, 0 }, { 1, 0 } } },
    { { { 1, -1.2f }, { 4.6f, 0 }, { 1, -1.2f } }, { { 0, -1 }, { 3.2f, 0 }, { -1, 2 } } },
};
typedef struct {
    entity home;    // 0: the town from above
    byte view;
    byte night;
    char name[32];
} zox_tst_vh_shot;
zox_tst_vh_shot zox_tst_vh_shots[zox_tst_vh_shots_max];
byte zox_tst_vh_count = 0;
byte zox_tst_vh_stage = 0;
byte zox_tst_vh_found = 0;
int zox_tst_vh_settled = 0;
entity zox_tst_vh_town = 0;

// the home of a type (255: any of two levels) and facing (255: any) nearest the player, 0 if none
static inline entity zox_tst_vh_find(ecs* world, byte type, byte facing, float3 player, float scale) {
    entity nearest = 0;
    float best = 0;
    ecs_iter_t it = ecs_each_id(world, type == home_type_elder ? zox_id(ElderHouse) : zox_id(Home));
    while (ecs_each_next(&it)) {
        for (int i = 0; i < it.count; i++) {
            const entity home = it.entities[i];
            const byte style = zox_getv(home, HomeStyle);
            if (zox_is_prefab(home) || (type != 255 && style != type) || (type == 255 && home_types[style].levels < 2) ||
                (facing != 255 && (town_home(world, home).facing & 3) != facing)) {
                continue;
            }
            const int2 c = zox_getv(home, BlockPosition2);
            const float d = float3_distance(player, (float3) { c.x * scale, player.y, c.y * scale });
            if (!nearest || d < best) {
                nearest = home;
                best = d;
            }
        }
    }
    return nearest;
}

// a town's homes, 0 for none
static inline uint zox_tst_vh_homes_in(ecs* world, entity town) {
    entity homes[zox_children_capacity];
    return zox_valid(town) ? zox_get_children_by_id(world, town, homes, zox_children_capacity, zox_id(Home)) : 0;
}

// a home's light by its left window: outside it, in it, the floor inside beside it, the room's middle (its floor)
static inline void zox_tst_vh_window_light(ecs* world, entity terrain, entity home, const char* name) {
    const TownHome h = town_home(world, home);
    const int x = home_half_local(&h).x;
    const int xs[4] = { -x - 1, -x, -x + 1, 0 }, ys[4] = { 3, 3, 2, 2 };
    int lit[4];
    for (int i = 0; i < 4; i++) {
        const int2 p = int2_add(h.center, build_turn(h.facing, xs[i], 0));
        lit[i] = zox_tst_ll_light(world, terrain, (int3) { p.x, h.floor + ys[i], p.y });
    }
    zox_log("[tst] [metric] view_home [%s] light outside its window [%i], in it [%i], the floor beside it [%i], the room's middle [%i]",
        name, lit[0], lit[1], lit[2], lit[3]);
}

// its shots: each type's views, then the town (of those homes', the one with the most)
static inline void zox_tst_vh_plan(ecs* world, float3 player, float scale) {
    const entity elder = zox_tst_vh_find(world, home_type_elder, 255, player, scale);
    for (byte v = 0; v < zox_tst_vh_elder_views * 2 && elder; v++) {
        const byte view = zox_tst_vh_views_count + 2 + v / 2;
        zox_tst_vh_shot* shot = &zox_tst_vh_shots[zox_tst_vh_count++];
        *shot = (zox_tst_vh_shot) { elder, view, v & 1, { 0 } };
        snprintf(shot->name, sizeof(shot->name), "elder_%s%s", zox_tst_vh_view_names[view], v & 1 ? "_night" : "");
    }
    for (byte t = 0; t < home_types_any; t++) {
        const entity home = zox_tst_vh_find(world, t, 255, player, scale);
        if (!home) {
            zox_log("[tst] view_home no [%s] home near", home_types[t].name);
            continue;
        }
        for (byte v = 0; v < (home_types[t].levels > 1 ? zox_tst_vh_views_count : 2); v++) {
            zox_tst_vh_shot* shot = &zox_tst_vh_shots[zox_tst_vh_count++];
            *shot = (zox_tst_vh_shot) { home, v, 0, { 0 } };
            snprintf(shot->name, sizeof(shot->name), "%s_%s", home_types[t].name, zox_tst_vh_view_names[v]);
        }
        const entity town = zox_get_parent(world, home);
        if (zox_tst_vh_homes_in(world, town) > zox_tst_vh_homes_in(world, zox_tst_vh_town)) {
            zox_tst_vh_town = town;
        }
    }
    zox_tst_vh_shots[zox_tst_vh_count++] = (zox_tst_vh_shot) { 0, 0, 0, "town" };
    for (byte f = 0; f < 4; f++) {
        const entity home = zox_tst_vh_find(world, 255, f, player, scale);
        for (byte v = 0; v < 2 && home; v++) {
            zox_tst_vh_shot* shot = &zox_tst_vh_shots[zox_tst_vh_count++];
            *shot = (zox_tst_vh_shot) { home, zox_tst_vh_views_count + v, 0, { 0 } };
            snprintf(shot->name, sizeof(shot->name), "f%i_%s", f, zox_tst_vh_view_names[zox_tst_vh_views_count + v]);
        }
    }
}

// a point of a view in the home's frame to the world, kept inside its walls if inside
static inline float3 zox_tst_vh_point(const TownHome* h, const float p[3][2], float scale, byte inside) {
    const int2 half = home_half_local(h);
    float x = p[0][0] * half.x + p[0][1], z = p[2][0] * half.y + p[2][1];
    if (inside && x < 0.6f - half.x) {
        x = 0.6f - half.x;
    }
    float2 turned;
    switch (h->facing & 3) {
        case 1: turned = (float2) { z, -x }; break;
        case 2: turned = (float2) { -x, -z }; break;
        case 3: turned = (float2) { -z, x }; break;
        default: turned = (float2) { x, z }; break;
    }
    return (float3) { (h->center.x + turned.x + 0.5f) * scale, (h->floor + p[1][0]) * scale, (h->center.y + turned.y + 0.5f) * scale };
}

// a shot's eye and target: a home's view, or its town from high over its middle
static inline void zox_tst_vh_view(ecs* world, entity terrain, const zox_tst_vh_shot* shot, float scale, float3* eye, float3* target) {
    if (shot->home) {
        const TownHome h = town_home(world, shot->home);
        const byte inside = shot->view >= zox_tst_vh_views_count && shot->view < zox_tst_vh_views_count + 2;
        *eye = zox_tst_vh_point(&h, zox_tst_vh_views[shot->view][0], scale, inside);
        *target = zox_tst_vh_point(&h, zox_tst_vh_views[shot->view][1], scale, inside);
        return;
    }
    const int2 center = zox_getv(zox_tst_vh_town, BlockPosition2);
    const byte2 size = zox_getv(zox_tst_vh_town, TownSize);
    *target = zox_tst_aesthetic_at(world, terrain, center, 0, scale);
    *eye = zox_tst_aesthetic_at(world, terrain, (int2) { center.x, center.y - size.y / 4 }, size.y * 0.7f, scale);
}

byte zox_tst_view_home_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    if (zox_screenshot_request[0]) {
        zox_tst_waiting = "a home shot's screenshot";
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    const entity terrain = zox_get_link(world, character, TerrainLink);
    const float scale = zox_getv(terrain, BlockScale);
    if (!zox_tst_vh_found) {
        zox_tst_vh_found = 1;
        zox_tst_vh_plan(world, zox_getv(character, Position3D), scale);
        return 0;
    }
    if (zox_tst_vh_stage >= zox_tst_vh_count || !zox_tst_vh_town) {
        return 1;
    }
    const zox_tst_vh_shot* shot = &zox_tst_vh_shots[zox_tst_vh_stage];
    // noon, or midnight: its realm's clock held there (a realm starts in the morning, sun_day_start), rooms lit by day
    const entity realm = zox_get_link(world, terrain, RealmLink);
    if (zox_valid(realm) && zox_has(realm, ClockTime)) {
        zox_setv(realm, ClockTime, ((shot->night ? 1 : 0.5) - sun_day_start) * sun_day_length);
    }
    zox_tst_aesthetic_settled = 1;
    float3 eye, target;
    zox_tst_vh_view(world, terrain, shot, scale, &eye, &target);
    const entity camera = zox_tst_aesthetic_camera(world, eye, target);
    // the player kept out of the shots: invisible, still, at its own home's door
    const entity home = shot->home ? shot->home : zox_tst_vh_shots[0].home;
    const int2 door = home_door_front(world, home);
    zox_setv(character, Position3D, ((float3) { (door.x + 0.5f) * scale, (zox_getv(home, HomeFloor) + 3) * scale, (door.y + 0.5f) * scale }));
    zox_setv(character, Velocity3D, float3_zero);
    zox_add(character, Invisible);
    const int busy = zox_tst_terrain_busy(world, local_terrain);
    zox_tst_vh_settled = !camera || !zox_tst_aesthetic_settled || zox_tst_stream_dirty(world, camera) || busy ?
        0 : zox_tst_vh_settled + 1;
    zox_tst_waiting = "a home shot to settle";
    zox_tst_progress(zox_tst_vh_stage * 1000000.0 + busy * 10 + zox_tst_vh_settled);
    if (zox_tst_vh_settled < 20) {
        return 0;
    }
    if (shot->home && shot->view == 1) {
        zox_tst_vh_window_light(world, terrain, shot->home, shot->name);
    }
    char name[64];
    snprintf(name, sizeof(name), "home/%s.bmp", shot->name);
    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(name));
    zox_log("[tst] view_home [%s]", zox_tst_path(name));
    zox_tst_vh_stage++;
    zox_tst_vh_settled = 0;
    return 0;
}

void zox_tst_view_home_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_vh_town, "no homes near the player");
    zox_tst_check(zox_tst_vh_count > 3, "homes of one type near the player, [%i] shots", zox_tst_vh_count);
}
