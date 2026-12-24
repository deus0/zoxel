// tst: in_dungeon, a player's character inside a dungeon has InDungeon and DungeonLink (in_dungeon_system)
//  - bare: a terrain at half a block a unit, a dungeon of a room and a corridor beside it, a character moved about
//  - in its room, then its corridor: linked and in; in the rock between, inside its bounds: neither; on the ground over
//    it: neither
//  - run: bash bsh/tst.sh in_dungeon
#define zox_tst_ind_spots 4
#define zox_tst_ind_frames 4        // a spot: its link, then its tag a frame later
static const int3 zox_tst_ind_blocks[zox_tst_ind_spots] = { { -13, 12, 14 }, { -13, 16, 14 }, { -5, 11, 13 }, { -13, 30, 14 } };
static const byte zox_tst_ind_in[zox_tst_ind_spots] = { 1, 0, 1, 0 };
static entity zox_tst_ind_character, zox_tst_ind_dungeon;
static int zox_tst_ind_frame = 0;

static void zox_tst_ind_box(ecs* world, entity tag, int3 at, int3 size) {
    const entity e = zox_new();
    zox_add_id(e, tag);
    zox_setv(e, BlockPosition, at);
    zox_setv(e, BlockSize, size);
    zox_set_parent(world, e, zox_tst_ind_dungeon);
}

static byte zox_tst_in_dungeon_ready(ecs* world) {
    if (!zox_tst_ind_character) {
        const entity terrain = zox_new();
        zox_setv(terrain, BlockScale, 0.5f);
        zox_tst_ind_dungeon = zox_new();
        zox_add(zox_tst_ind_dungeon, Dungeon);
        zox_setv(zox_tst_ind_dungeon, DungeonBoundsMin, ((int3) { -18, 8, 8 }));
        zox_setv(zox_tst_ind_dungeon, DungeonBoundsMax, ((int3) { 2, 30, 20 }));
        zox_tst_ind_box(world, zox_id(DungeonRoom), (int3) { -16, 10, 10 }, (int3) { 8, 5, 8 });
        zox_tst_ind_box(world, zox_id(DungeonCorridor), (int3) { -9, 10, 13 }, (int3) { 9, 3, 2 });
        zox_tst_ind_character = zox_new();
        zox_add(zox_tst_ind_character, PlayerCharacter);
        zox_set_link(world, zox_tst_ind_character, TerrainLink, terrain);
    } else if (!(zox_tst_ind_frame % zox_tst_ind_frames)) {
        const int spot = zox_tst_ind_frame / zox_tst_ind_frames - 1;
        const byte in = zox_has(zox_tst_ind_character, InDungeon);
        const entity link = zox_get_link(world, zox_tst_ind_character, DungeonLink);
        zox_tst_check(in == zox_tst_ind_in[spot], "at spot [%i] InDungeon is [%i], not [%i]", spot, in, zox_tst_ind_in[spot]);
        zox_tst_check(link == (zox_tst_ind_in[spot] ? zox_tst_ind_dungeon : 0), "at spot [%i] its dungeon is wrong", spot);
    }
    const int next = zox_tst_ind_frame / zox_tst_ind_frames;
    if (next == zox_tst_ind_spots) {
        return 1;
    }
    if (!(zox_tst_ind_frame++ % zox_tst_ind_frames)) {
        const int3 block = zox_tst_ind_blocks[next];
        zox_setv(zox_tst_ind_character, Position3D, ((float3) { block.x * 0.5f + 0.2f, block.y * 0.5f + 0.2f, block.z * 0.5f + 0.2f }));
    }
    return 0;
}

static void zox_tst_in_dungeon_check(ecs* world) {
    (void) world;
}
