// tst: npc_wander, naturally spawned npcs in a real game move after their spawn initialization
//  - records each nearby npc's behaviour, movement locks, velocity and displacement over four simulated seconds
//  - a manual game reproduction on the generated-world streamer fixture: no substitute npc or shortened spawn path
//  - run: bash bsh/game_tests/run.sh npc_wander
#define zox_tst_nw_max 64
typedef struct {
    entity npc;
    float3 start;
    float elapsed;
    float next_log;
} zox_tst_nw_npc;
static zox_tst_nw_npc zox_tst_nw_npcs[zox_tst_nw_max];
static int zox_tst_nw_count = 0;
static byte zox_tst_nw_started = 0;
static entity zox_tst_nw_streamer = 0;

static byte zox_tst_nw_ready_npc(ecs* world, entity npc) {
    return zox_valid(npc) && zox_has(npc, Npc) && !zox_is_prefab(npc) &&
        !zox_has(npc, PreInitialize) && !zox_has(npc, Initialize) && zox_has(npc, Position3D);
}

byte zox_tst_npc_wander_ready(ecs* world) {
    const entity terrain = zox_tst_generated_world_ready(world);
    if (!zox_valid(terrain)) {
        return 0;
    }
    if (!zox_valid(zox_tst_nw_streamer)) {
        const float chunk = octree_size(zox_getv(terrain, NodeDepth)) * zox_getv(terrain, BlockScale);
        zox_tst_nw_streamer = spawn_streamer(world, prefab_streamer, terrain, (float3) { chunk * 0.5f, chunk, chunk * 0.5f });
        zox_setv(zox_tst_nw_streamer, StreamerLevel, stream_level_tunk);
        return 0;
    }
    const entity realm = zox_get_parent(world, terrain);
    if (!zox_tst_nw_started) {
        zox_tst_waiting = "naturally spawned, initialized npcs";
        iter children = zox_children(world, realm);
        while (zox_children_next(children)) {
            for (int i = 0; i < children.count && zox_tst_nw_count < zox_tst_nw_max; i++) {
                const entity npc = children.entities[i];
                if (!zox_tst_nw_ready_npc(world, npc)) {
                    continue;
                }
                zox_tst_nw_npcs[zox_tst_nw_count++] = (zox_tst_nw_npc) {
                    .npc = npc,
                    .start = zox_getv(npc, Position3D),
                    .next_log = 1,
                };
            }
        }
        if (!zox_tst_nw_count) {
            return 0;
        }
        zox_tst_nw_started = 1;
        zox_log("[tst] npc_wander watching [%i] naturally spawned npcs", zox_tst_nw_count);
        return 0;
    }
    int finished = 0;
    for (int i = 0; i < zox_tst_nw_count; i++) {
        zox_tst_nw_npc* watch = &zox_tst_nw_npcs[i];
        const entity npc = watch->npc;
        if (!zox_valid(npc)) {
            finished++;
            continue;
        }
        watch->elapsed += zox_has(npc, ClockDelta) ? zox_getv(npc, ClockDelta) : 0;
        if (watch->elapsed >= watch->next_log) {
            const float3 at = zox_getv(npc, Position3D);
            const float3 velocity = zox_getv(npc, Velocity3D);
            zox_log("[tst] npc [%s] t [%.1f] behaviour [%i] locks [%i] disabled [%i] move [%i] speed [%.2f] velocity [%.2f %.2f %.2f] at [%.2f %.2f %.2f]",
                zox_getn(npc), watch->elapsed, zox_getv(npc, Behaviour),
                zox_has(npc, MovementLocks) ? zox_getv(npc, MovementLocks) : 0, zox_has(npc, DisableMovement),
                zox_getv(npc, MoveForwards), zox_getv(npc, MoveSpeed), velocity.x, velocity.y, velocity.z, at.x, at.y, at.z);
            watch->next_log += 1;
        }
        finished += watch->elapsed >= 4;
    }
    zox_tst_progress(finished);
    zox_tst_waiting = "four simulated seconds of natural npc movement";
    return finished == zox_tst_nw_count;
}

void zox_tst_npc_wander_check(ecs* world) {
    (void) world;
    int residual_locks = 0, eligible = 0, moved = 0, missing = 0;
    for (int i = 0; i < zox_tst_nw_count; i++) {
        zox_tst_nw_npc* watch = &zox_tst_nw_npcs[i];
        const entity npc = watch->npc;
        if (!zox_valid(npc)) {
            missing++;
            continue;
        }
        const byte locks = zox_has(npc, MovementLocks) ? zox_getv(npc, MovementLocks) : 0;
        residual_locks += (locks & (movement_lock_chunk | movement_lock_bounds)) != 0;
        const float3 at = zox_getv(npc, Position3D);
        const float3 delta = float3_subtract(at, watch->start);
        const float distance = sqrtf(delta.x * delta.x + delta.z * delta.z);
        const byte expected = !zox_has(npc, Sleeping) && !zox_has(npc, Dead) && !zox_has(npc, PreDeath) &&
            zox_getv(npc, Behaviour) != zox_behaviour_idle && !(locks & movement_lock_dialogue);
        if (expected) {
            eligible++;
            moved += distance > 0.05f;
        }
        const entity vox = zox_get_link(world, npc, VoxLink);
        zox_log("[tst] npc_wander [%s] behaviour [%i] locks [%i] move [%i] displacement [%.3f] unique [%i] skeleton [%i] generate [%i] vox [%i] dirty [%i/%i] clone [%i]",
            zox_getn(npc), zox_getv(npc, Behaviour), locks, zox_getv(npc, MoveForwards), distance,
            zox_has(npc, CharacterUnique), zox_has(npc, SkeletonOwner), zox_getv(npc, GenerateCharacter), zox_valid(vox),
            zox_valid(vox) && zox_has(vox, VoxelNodeDirty), zox_valid(vox) && zox_has(vox, VoxelNodePostDirty),
            zox_valid(vox) && zox_has(vox, CloneVox) ? zox_getv(vox, CloneVox) : -1);
    }
    zox_log("[tst] [metric] npc_wander [%i] npcs, [%i] eligible, [%i] moved, [%i] residual spawn locks, [%i] deleted",
        zox_tst_nw_count, eligible, moved, residual_locks, missing);
    zox_tst_check(zox_tst_nw_count > 0, "no naturally spawned npcs watched");
    zox_tst_check(!residual_locks, "[%i] npcs still have chunk or bounds movement locks after four seconds", residual_locks);
    zox_tst_check(eligible > 0, "none of the natural npcs were expected to move");
    zox_tst_check(moved > 0, "none of [%i] eligible natural npcs moved", eligible);
}

void zox_tsts_npc_wander(ecs* world) {
    (void) world;
    zox_tst_add("npc_wander", zox_tst_npc_wander_ready, zox_tst_npc_wander_check, 120);
    zox_tst_set_setup("npc_wander", zox_tst_world_setup, 1);
    zox_tst_set_game("npc_wander");
}
