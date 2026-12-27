// tst: menu_block_res, a saved Block Res is the menu realm's from the start, whichever comes first: its walls' faces and
//  its torches drawn at it; changed then, they follow
//  - run: bash bsh/tst.sh menu_block_res
#define zox_tst_mbr_res 1

void zox_tst_menu_block_res_setup() {
    zox_tst_menu_realm_setup();
    snprintf(zox_saves_root, sizeof(zox_saves_root), "%s", zox_tst_path("menu_block_res"));
    zox_mkdir(zox_saves_root);
    FILE* file = fopen(get_settings_file(game_name), "w");
    zox_tst_check(file, "no settings file at [%s]", zox_saves_root);
    if (file) {
        fprintf(file, "Block Res:byte:%i\n", zox_tst_mbr_res);
        fclose(file);
    }
}

// the menu realm's walls' faces across, on its tilemap made and settled, and a torch's lod, 0 till there are some
static int2 zox_tst_mbr_drawn(ecs* world) {
    const entity realm = zox_tst_mr_realm(world);
    const entity tilemap = zox_valid(realm) ? zox_get_link(world, realm, Tilemap) : 0;
    if (!zox_valid(tilemap) || zox_has(realm, BlocksTilemapUpdate) || zox_has(tilemap, Generating)) {
        return int2_zero;
    }
    int2 drawn = { zox_getv(tilemap, TextureSize).x / int_max(1, zox_getv(tilemap, TilemapSize).x), 0 };
    zox_each_begin(VodeFire);
        const entity mesh = zox_get_link(world, zox_get_parent(world, e), InstanceLink);
        drawn.y = zox_valid(mesh) ? zox_getv(mesh, RenderDepth) : drawn.y;
    zox_each_end();
    return drawn;
}

static byte zox_tst_menu_block_res_ready(ecs* world) {
    static byte raised;
    const int2 drawn = zox_tst_mbr_drawn(world);
    zox_tst_waiting = raised ? "the halls at the raised one" : "the menu realm's halls";
    if (!raised && drawn.y) {
        zox_tst_check(block_depth == zox_tst_mbr_res && drawn.x == octree_size(zox_tst_mbr_res) && drawn.y == zox_tst_mbr_res,
            "Block Res is [%i], the walls' faces [%i] across, a torch drawn at [%i]", block_depth, drawn.x, drawn.y);
        set_setting_byte(world, get_settings(world), "Block Res", zox_tst_mbr_res + 1);
        raised = 1;
        return 0;
    }
    return raised && drawn.x == octree_size(zox_tst_mbr_res + 1) && drawn.y == zox_tst_mbr_res + 1;
}

static void zox_tst_menu_block_res_check(ecs* world) {
    (void) world;
}
