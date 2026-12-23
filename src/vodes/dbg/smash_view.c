// --smash-view <folder>: pictures of a realm's first smashable blocks (BlockSmash) being broken, then quits
//  (bsh/tools/view_smash.sh, with --autostart: a new realm's own land and light)
//  - a brick floor built over its player, a row of them on it, the camera freed onto them
//  - whole, chips flying, three depths of cracks, the break, falling, lying
#define smash_view_blocks 3
#define smash_view_high 14          // blocks over the player
#define smash_view_wait 240.0       // seconds, then it gives up

typedef struct {
    char out[200];
    byte stage;
    double time;            // its stage's start
    double begun;
    int3 floor;             // its floor's middle
    int count;
} SmashView;
zoxc_custom(SmashView);

// a picture: its name, a hit before it down to this much of the block's health (1 none), its seconds after the last
typedef struct {
    const char* name;
    float health;
    float after;
} smash_view_shot;
static const smash_view_shot smash_view_shots[] = { { "1_whole", 1, 18 }, { "2_chips", 0.75f, 0.2f }, { "3_crack", 1, 0.9f },
    { "4_crack", 0.45f, 1.2f }, { "5_crack", 0.12f, 1.2f }, { "6_break", 0, 0.45f }, { "7_fall", 1, 0.7f }, { "8_lying", 1, 2.5f } };
#define smash_view_shots_count (sizeof(smash_view_shots) / sizeof(smash_view_shots[0]))

static inline int3 smash_view_place(const SmashView* view, int i) {
    return (int3) { view->floor.x + (i * 2 - view->count + 1), view->floor.y + 1, view->floor.z };
}

// its floor and blocks queued, 0 till the chunks there are loaded
static byte smash_view_build(ecs* world, SmashView* view, entity character, entity terrain) {
    const entity realm = zox_get_parent(world, terrain);
    const entity bricks = zox_get_child_by_id(world, realm, zox_id(BlockBricks));
    const float3 p = float3_scale(zox_getv(character, Position3D), 1 / zox_getv(terrain, BlockScale));
    view->floor = (int3) { (int) floorf(p.x), (int) floorf(p.y) + smash_view_high, (int) floorf(p.z) };
    byte3 local;
    for (int x = -6; x <= 6; x += 6) for (int z = -5; z <= 5; z += 5) {
        const entity chunk = terrain_chunk_local(world, terrain, (int3) { view->floor.x + x, view->floor.y, view->floor.z + z }, &local);
        if (!zox_valid(chunk) || zox_has(chunk, Generating)) {
            return 0;
        }
    }
    for (int x = -6; x <= 6; x++) for (int z = -5; z <= 5; z++) {
        const int3 at = { view->floor.x + x, view->floor.y, view->floor.z + z };
        const entity chunk = terrain_chunk_local(world, terrain, at, &local);
        a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = zox_getv(bricks, BlockIndex), .position = local });
    }
    const BlockLinks* blocks = zox_get(realm, BlockLinks);
    byte values[smash_view_blocks];
    for (int i = 0; i < blocks->length && view->count < smash_view_blocks; i++) {
        if (zox_has(blocks->value[i], BlockSmash)) {
            values[view->count++] = zox_getv(blocks->value[i], BlockIndex);
        }
    }
    for (int i = 0; i < view->count; i++) {
        const entity chunk = terrain_chunk_local(world, terrain, smash_view_place(view, i), &local);
        a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = values[i], .position = local });
    }
    return 1;
}

// each block hit on the side the camera sees, till it has that much of its health
static void smash_view_hit(ecs* world, const SmashView* view, entity terrain, float health) {
    const float scale = zox_getv(terrain, BlockScale);
    for (int i = 0; i < view->count; i++) {
        const int3 at = smash_view_place(view, i);
        const entity vode = terrain_vode_at(world, terrain, at);
        if (!zox_valid(vode)) {
            continue;
        }
        const entity stat = block_health_stat(world, vode);
        const float most = zox_valid(stat) ? zox_getv(stat, StatValueMax) : zox_getv(zox_get_link(world, vode, BlockLink), BlockHealth).x;
        const float has = zox_valid(stat) ? zox_getv(stat, StatValue) : most;
        const float3 hit = { (at.x + 0.6f) * scale, (at.y + 0.6f) * scale, (at.z + 1) * scale };
        byte3 local;
        const entity chunk = terrain_chunk_local(world, terrain, at, &local);
        a_BlockDamageQueue(zox_getm(chunk, BlockDamageQueue), (BlockDamageUpdate) { .position = local, .hit = hit,
            .normal = { 0, 0, 1 }, .damage = health > 0 ? fmaxf(0.5f, has - most * health) : most * 4 });
    }
}

void smash_view_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(SmashView);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(SmashView, view);
        const double now = zox_current_time;
        view->begun = view->begun ? view->begun : now;
        if (now - view->begun > smash_view_wait) {
            zox_loge("[smash] gave up at picture [%i]", view->stage);
            engine_end();
            continue;
        }
        const entity player = zox_players[0];
        const entity character = zox_valid(player) ? zox_get_link(world, player, CharacterLink) : 0;
        const entity terrain = zox_valid(character) ? zox_get_link(world, character, TerrainLink) : 0;
        if (!zox_valid(terrain) || zox_screenshot_request[0]) {
            continue;
        }
        if (!view->stage) {
            if (smash_view_build(world, view, character, terrain)) {
                view->stage = 1;
                view->time = now;
            }
            continue;
        }
        const entity camera = zox_get_link(world, player, CameraLink);
        if (zox_get_parent(world, camera)) {
            zox_set_parent(world, camera, 0);
        }
        const float scale = zox_getv(terrain, BlockScale);
        const float3 middle = { (view->floor.x + 0.5f) * scale, (view->floor.y + 1.25f) * scale, (view->floor.z + 0.5f) * scale };
        const float3 eye = float3_add(middle, float3_scale((float3) { 0.4f, 1.3f, 2.5f }, scale));
        zox_setv(camera, Position3D, eye);
        zox_setv(camera, Rotation3D, camera_look_at(eye, middle));
        const byte shot = view->stage - 1;
        if (shot >= smash_view_shots_count) {
            engine_end();
            continue;
        }
        if (now - view->time < smash_view_shots[shot].after) {
            continue;
        }
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s/%s.bmp", view->out, smash_view_shots[shot].name);
        view->stage++;
        view->time = now;
        if (shot + 1u < smash_view_shots_count && smash_view_shots[shot + 1].health < 1) {
            smash_view_hit(world, view, terrain, smash_view_shots[shot + 1].health);
        }
    }
    zox_sys_on_end();
} zoxd_system(smash_view_system);
