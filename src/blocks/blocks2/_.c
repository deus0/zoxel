// Realm-owned tile definitions with byte indices and procedural textures.
zox_tag(Block2);

entity prefab_block2;

entity find_block2(ecs* world, entity realm, byte index) {
    if (!index || !zox_valid(realm)) {
        return 0;
    }
    iter children = zox_children(world, realm);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity block = children.entities[i];
            if (zox_has(block, Block2) && zox_getv(block, BlockIndex) == index) {
                zox_children_end(children);
                return block;
            }
        }
    }
    return 0;
}

entity spawn_block2(ecs* world, entity realm, byte index, lint seed, const char* name, color fill, entity kind) {
    if (!index || !zox_valid(realm) || find_block2(world, realm, index)) {
        return 0;
    }
    zox_instance(prefab_block2);
    zox_set_unique_name(e, name);
    set_ZoxName(world, e, name);
    zox_setv(e, BlockIndex, index);
    zox_setv(e, Seed, seed);
    zox_setv(e, Color, fill);
    if (kind) {
        zox_add_id(e, kind);
    }
    zox_set_parent(world, e, realm);

    const entity texture = spawn_texture_dirt(world, prefab_texture_noise, seed, fill);
    zox_link(world, texture, BlockLink, e);
    zox_setv(texture, ChildIndex, 0);
    zox_set_parent(world, texture, e);
    return e;
}

static entity spawn_prefab_block2(ecs* world) {
    zox_prefab();
    zox_prefab_name("block2");
    zox_add(e, Block2);
    zox_setv(e, ZoxName, 0);
    zox_setv(e, BlockIndex, 0);
    zox_setv(e, Seed, 0);
    zox_setv(e, Color, color_white);
    zox_setv(e, BlockCollider, zox_block_solid);
    zox_setv(e, BlockMaterial, zox_block_material_solid);
    zox_setv(e, BlockFriction, 1);
    return e;
}

#include "tilemap.c"

#ifdef zox_tests
#include "tst/_.c"
#endif

void import_blocks2(ecs* world) {
    zox_module(blocks2);
    zoxd_tag(Block2);
    zox_system(tilemap2_uv_system, zoxp_update,
        [in] textures.TilemapSize,
        [out] textures.TilemapUVs,
        [none] textures.Tilemap2,
        [none] textures.GenerateTilemapUVs);
    prefab_block2 = spawn_prefab_block2(world);
#ifdef zox_tests
    zox_tsts_blocks2();
#endif
}
