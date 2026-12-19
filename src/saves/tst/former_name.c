// tst: save_tree_former_name, a tree saved when its prefab was named by what it's called (glintor_coin) loads
//  after the prefab has a key of its own (ore_0_coin): found by its ZoxName among its parent's children
//  - antithesis: a prefab with neither its old key nor its name isn't guessed: its tree doesn't load
static entity zox_tst_former_definition(ecs* world, entity holder, const char* key, const char* name) {
    const entity e = zox_new();
    zox_make_prefab(e);
    zox_set_parent(world, e, holder);
    zox_set_name(e, key);
    set_ZoxName(world, e, name);
    zox_setv(e, SaveTestUint, 5);
    return e;
}

// a tree of a member of a prefab, written to path, deleted: its member's ID
static ulong zox_tst_former_write(ecs* world, const char* path, entity prefab, ulong* root_id) {
    const entity root = zox_new();
    zox_add(root, Saver);
    *root_id = assign_entity_id(world, root);
    const entity member = zox_ins(world, prefab);
    zox_set_parent(world, member, root);
    const ulong member_id = assign_entity_id(world, member);
    zox_setv(member, SaveTestInt, 9);
    FILE* file = fopen(path, "wb");
    const byte written = file && save_tree_write(world, root, file);
    if (file) fclose(file);
    zox_tst_check(written, "the tree didn't write");
    zox_delete(root);
    return member_id;
}

static entity zox_tst_former_read(ecs* world, const char* path) {
    FILE* file = fopen(path, "rb");
    const entity root = file ? save_tree_read(world, file) : 0;
    if (file) fclose(file);
    return root;
}

static void zox_tst_save_tree_former_name_check(ecs* world) {
    const char* path = zox_tst_path("former-name.zox");
    const char* stray_path = zox_tst_path("former-name-stray.zox");
    const entity holder = zox_new();
    zox_make_prefab(holder);
    zox_set_name(holder, "former_fixture");
    const entity coin = zox_tst_former_definition(world, holder, "glintor_coin", "glintor coin");
    const entity other = zox_tst_former_definition(world, holder, "glimmer_coin", "a coin");
    ulong root_id, stray_root_id;
    const ulong member_id = zox_tst_former_write(world, path, coin, &root_id);
    zox_tst_former_write(world, stray_path, other, &stray_root_id);
    // keys of their own now: the coin's name is its old key, the other's isn't (its name changed too)
    zox_set_name(coin, "ore_0_coin");
    zox_set_name(other, "ore_1_coin");
    const entity root = zox_tst_former_read(world, path);
    zox_tst_check(root && resolve_entity_id(world, root_id) == root, "the tree didn't load");
    const entity loaded = resolve_entity_id(world, member_id);
    zox_tst_check(loaded && zox_get_prefab(world, loaded) == coin, "the member isn't its prefab's, found by its former name");
    zox_tst_check(loaded && zox_getv(loaded, SaveTestUint) == 5 && zox_getv(loaded, SaveTestInt) == 9,
        "the member lost its prefab's or its own values");
    // antithesis: no prefab of the old key or name, the tree doesn't load (kept, not guessed)
    const entity stray = zox_tst_former_read(world, stray_path);
    zox_tst_check(!stray, "a tree whose prefab has neither its key nor its name loaded");
    if (root) zox_delete(root);
    if (stray) zox_delete(stray);
    zox_delete(holder);
    remove(path);
    remove(stray_path);
}
