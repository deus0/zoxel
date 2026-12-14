// tst: datagrid_empty, an empty data grid (an empty quest tab) spawns its one cell with no data
//  - its data array past its length is the caller's stack: a stale id there (3, flecs' Poly) was linked as the cell's
//    DataLink and flecs aborted at the merge (xr_navigator, round the taskbar to the quest log)
//  - a page on the player's canvas, its cells from an array of length 0 holding 3: its icon and label have no DataLink,
//    two frames later still running
//  - run: bash bsh/tst.sh datagrid_empty
int zox_tst_dge_frames = 0;
entity zox_tst_dge_page = 0;
byte zox_tst_dge_unlinked = 0;

byte zox_tst_datagrid_empty_ready(ecs* world) {
    const entity player = dbg_player;
    const entity canvas = zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0;
    if (!zox_valid(canvas)) {
        zox_tst_waiting = "the player's canvas";
        return 0;
    }
    const int f = ++zox_tst_dge_frames;
    if (f == 1) {
        const entity stale[1] = { 3 };
        const entity2 page = spawn_grid_page(world, canvas, int2_single(64));
        spawn_datagrid_cells(world, page.y, 0, stale, 0, prefab_frame, prefab_icon, prefab_label2, 3, byte2_single(1), 0);
        zox_tst_dge_page = page.x;
        return 0;
    }
    if (f == 3) {
        entity cells[8];
        const uint n = zox_get_children_by_id_recursive(world, zox_tst_dge_page, cells, 8, zox_id(DataUI), 0);
        zox_tst_dge_unlinked = n > 0;
        for (uint i = 0; i < n; i++) {
            zox_tst_dge_unlinked &= !zox_get_link(world, cells[i], DataLink);
        }
        zox_delete(zox_tst_dge_page);
        return 1;
    }
    return 0;
}

void zox_tst_datagrid_empty_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_dge_unlinked, "an empty grid's cell is linked to data (or has no cell)");
}
