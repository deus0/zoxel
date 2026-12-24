// tst: active_octree_file, save_active_octree then load_active_octree through a file (fun/active.c)
//  - two places set at depth 1 come back set, an unset place 0: the file is 19 bytes, 1 section (2) + 9 nodes' 2 each
//    (the root and its 8 leaves, a node's value and its has-kids byte)
//  - an empty one writes nothing: 0 bytes, loading those 0 bytes fails and leaves the tree empty
//  - active_octree_any is 0 while empty, 1 with the two places set
//  - run: bash bsh/tst.sh active_octree_file

static byte zox_tst_active_octree_file_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_active_octree_file_check(ecs* world) {
    (void) world;
    // an empty tree: nothing on
    ActiveOctree actives;
    create_ActiveOctree(&actives);
    zox_tst_check(!active_octree_any(&actives), "an empty tree reads [%i] for anything on", active_octree_any(&actives));
    // two places set, depth 1
    const byte3 places[2] = { { 0, 0, 0 }, { 1, 1, 1 } };
    for (byte i = 0; i < 2; i++) {
        set_ActiveOctree(&actives, 1, places[i], 1);
    }
    zox_tst_check(active_octree_any(&actives), "two places set read [%i] for anything on", active_octree_any(&actives));
    // 1 section byte (active_octree_section) + the root's 2 (value, has kids) + 8 leaves' 2 each = 19
    FILE* file = tmpfile();
    zox_tst_check(file != NULL, "tmpfile failed");
    if (!file) {
        collapse_ActiveOctree(&actives);
        return;
    }
    zox_tst_check(save_active_octree(file, &actives), "saving the two places failed");
    const long size = ftell(file);
    zox_tst_check(size == 19, "the two places saved [%li] bytes, worked out 19", size);
    rewind(file);
    byte section = 0;
    zox_tst_check(fread(&section, 1, 1, file) == 1 && section == active_octree_section, "the section byte read [%i], the tree's is [%i]", section, active_octree_section);
    ActiveOctree loaded;
    create_ActiveOctree(&loaded);
    zox_tst_check(load_active_octree(file, &loaded), "loading the two places failed");
    for (byte i = 0; i < 2; i++) {
        zox_tst_check(getv_ActiveOctree(&loaded, 1, places[i]) == 1, "place %i didn't come back", i);
    }
    zox_tst_check(getv_ActiveOctree(&loaded, 1, (byte3) { 1, 0, 0 }) == 0, "an unset place reads [%i]", getv_ActiveOctree(&loaded, 1, (byte3) { 1, 0, 0 }));
    zox_tst_check(count_nodes_ActiveOctree(&loaded) == count_nodes_ActiveOctree(&actives) && count_nodes_ActiveOctree(&loaded) == 9, "the loaded tree has [%i] nodes, the saved [%i]", count_nodes_ActiveOctree(&loaded), count_nodes_ActiveOctree(&actives));
    fclose(file);
    collapse_ActiveOctree(&actives);
    collapse_ActiveOctree(&loaded);
    // an empty one writes nothing, its 0 bytes load as a failure leaving the tree empty
    file = tmpfile();
    zox_tst_check(file != NULL, "tmpfile failed");
    if (!file) {
        return;
    }
    ActiveOctree empty;
    create_ActiveOctree(&empty);
    zox_tst_check(save_active_octree(file, &empty), "saving an empty tree failed");
    const long empty_size = ftell(file);
    zox_tst_check(empty_size == 0, "an empty tree saved [%li] bytes", empty_size);
    rewind(file);
    ActiveOctree after;
    create_ActiveOctree(&after);
    zox_tst_check(!load_active_octree(file, &after), "loading 0 bytes read [%i]", load_active_octree(file, &after));
    zox_tst_check(!active_octree_any(&after), "after loading 0 bytes the tree reads [%i] for anything on", active_octree_any(&after));
    fclose(file);
    collapse_ActiveOctree(&empty);
    collapse_ActiveOctree(&after);
}
