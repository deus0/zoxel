// tst: npc_sight, who an npc sees and what it does about it (sys/sight.c: npc_sight_system, monster_aggro_system)
//  - bare npcs, each in a chunk of its own with who's there, a terrain of one block (a wall between the first npc and its
//    player): no bodies, streaming or player
//  - a monster fights a player ahead, close behind it or in the next chunk; not one far behind, too far, past the wall or
//    dead. A pal sees them, and leaves them be
//  - a villager fights a monster, even one further than a player, and only looks at a player
//  - run: bash bsh/tst.sh npc_sight
typedef struct {
    const char* name;
    byte villager, pal, next_chunk, dead;
    float player, monster;  // how far ahead each is, under 0 behind, 0 not there
    byte sees, fights;      // 1 the player, 2 the monster
} zox_tst_sight_case;
static const zox_tst_sight_case zox_tst_sight_cases[] = {
    { "a monster, a wall between", .player = 5 },
    { "a monster, a player ahead", .player = 5, .sees = 1, .fights = 1 },
    { "a monster, a player behind", .player = -5 },
    { "a monster, a player close behind", .player = -1.5f, .sees = 1, .fights = 1 },
    { "a monster, a player too far", .player = 9 },
    { "a monster, a player in the next chunk", .next_chunk = 1, .player = 5, .sees = 1, .fights = 1 },
    { "a monster, a dead player", .dead = 1, .player = 5 },
    { "a pal, a player ahead", .pal = 1, .player = 5, .sees = 1 },
    { "a villager, a player ahead", .villager = 1, .player = 5, .sees = 1 },
    { "a villager, a monster past a player", .villager = 1, .player = 2, .monster = 5, .sees = 2, .fights = 1 },
};
#define zox_tst_sight_count (sizeof(zox_tst_sight_cases) / sizeof(*zox_tst_sight_cases))
static entity zox_tst_sight_npcs[zox_tst_sight_count], zox_tst_sight_seen[zox_tst_sight_count][2];
static int zox_tst_sight_frame;

static entity zox_tst_sight_terrain(ecs* world) {
    const entity terrain = zox_new();
    zox_setv(terrain, BlockScale, 1);
    zox_setv(terrain, NodeDepth, 1);
    ChunkLinks links = { .value = create_int3_hashmap(1) };
    zox_set_ptr(terrain, ChunkLinks, links);
    const entity wall = zox_new();
    zox_setv(wall, NodeDepth, 1);
    zox_setv(wall, VoxelNode, 0);
    set_VoxelNode(zox_getm(wall, VoxelNode), 1, byte3_zero, 1);
    int3_hashmap_add(zox_getm(terrain, ChunkLinks)->value, int3_zero, wall);
    return terrain;
}

static entity zox_tst_sight_character(ecs* world, entity chunk, float3 middle, float ahead) {
    const entity e = zox_new();
    zox_setv(e, Position3D, float3_add(middle, float3_scale(quaternion_to_normal(quaternion_identity), ahead)));
    add_to_ChunkEntities(zox_getm(chunk, ChunkEntities), e);
    return e;
}

static void zox_tst_sight_spawn(ecs* world, entity terrain, uint i) {
    const zox_tst_sight_case c = zox_tst_sight_cases[i];
    const entity chunk = zox_new(), next = zox_new();
    zox_setv(chunk, ChunkEntities, 0);
    zox_setv(next, ChunkEntities, 0);
    zox_set(chunk, ChunkNeighbors, { { [3] = next } });
    // the wall's block is at the first's middle, 2 ahead of it
    const float3 middle = float3_add((float3) { 0.5f + 100 * i, 0.5f, 0.5f }, float3_scale(quaternion_to_normal(quaternion_identity), -2));
    const entity e = zox_tst_sight_npcs[i] = zox_tst_sight_character(world, chunk, middle, 0);
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_setv(e, Bounds3D, float3_zero);
    zox_setv(e, Target, 0);
    zox_setv(e, CombatState, zox_combat_peace);
    zox_setv(e, LastCombatTime, 0);
    zox_set_link(world, e, TerrainLink, terrain);
    zox_set_link(world, e, ChunkLink, chunk);
    if (c.villager) {
        zox_add(e, Villager);
    } else {
        zox_add(e, Monster);
    }
    if (c.pal) {
        zox_link(world, e, AllyLink, zox_new());
    }
    if (c.player) {
        const entity player = zox_tst_sight_seen[i][0] = zox_tst_sight_character(world, c.next_chunk ? next : chunk, middle, c.player);
        zox_set_link(world, player, PlayerLink, zox_new());
        if (c.dead) {
            zox_add(player, Dead);
        }
    }
    if (c.monster) {
        const entity monster = zox_tst_sight_seen[i][1] = zox_tst_sight_character(world, chunk, middle, c.monster);
        zox_add(monster, Monster);
    }
    zox_add(e, Npc);
}

static byte zox_tst_npc_sight_ready(ecs* world) {
    if (!zox_tst_sight_frame) {
        const entity terrain = zox_tst_sight_terrain(world);
        for (uint i = 0; i < zox_tst_sight_count; i++) {
            zox_tst_sight_spawn(world, terrain, i);
        }
    }
    return zox_tst_sight_frame++ >= 4;
}

static void zox_tst_npc_sight_check(ecs* world) {
    for (uint i = 0; i < zox_tst_sight_count; i++) {
        const zox_tst_sight_case c = zox_tst_sight_cases[i];
        const entity e = zox_tst_sight_npcs[i], seen = zox_getv(e, Target);
        const entity expected = c.sees ? zox_tst_sight_seen[i][c.sees - 1] : 0;
        zox_tst_check(seen == expected, "%s: it saw %s", c.name, !seen ? "no one" : seen == zox_tst_sight_seen[i][0] ? "the player" : "the monster");
        zox_tst_check((zox_getv(e, CombatState) == zox_combat_battle) == c.fights, "%s: it %s", c.name, c.fights ? "didn't fight" : "fought");
        zox_tst_check(zox_get_link(world, e, AttackerLink) == (c.fights ? expected : 0), "%s: its attacker is wrong", c.name);
    }
}
