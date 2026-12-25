zox_tag(Voxel);
zox_tag(Block);
zox_tag(BlockBaked);
zox_tag(BlockVox);
zox_tag(BlockDungeon);
zox_tag(BlockWood);
zox_tag(BlockLeaves);
zox_tag(BlockBed);
zox_tag(BlockChest);         // a chest, 1 x 1 x 1, its direction in its block data (dungeons' treasure rooms)
zox_tag(BlockDoor);
zox_tag(BlockLamp);
zox_tag(BlockTable);         // a bedside table, 1 x 1 x 1 (towns' homes)
zox_tag(BlockTableLamp);     // a lamp stood on a table, 1 x 1 x 1, it gives off light
zox_tag(BlockPotPlant);      // a pot plant stood on a table, 1 x 1 x 1
zox_tag(BlockBookshelf);     // a bookshelf stood on the one under it, 1 x 1 x 1
zox_tag(BlockBarrel);        // a barrel stood on the one under it, 1 x 1 x 1
zox_tag(BlockCrate);          // a crate stood on the one under it, 1 x 1 x 1
zox_tag(BlockClayPot);        // a hollow clay jar stood on the one under it, 1 x 1 x 1
zox_tag(BlockAnvil);          // an anvil stood on the one under it, 1 x 1 x 1
zox_tag(BlockHayBale);         // a hay bale stood on the one under it, 1 x 1 x 1
zox_tag(BlockWoodpile);        // a woodpile stood on the one under it, 1 x 1 x 1
zox_tag(BlockFlowerBox);       // a flower box stood on the one under it, 1 x 1 x 1
zox_tag(BlockLanternPost);     // a lantern post stood on the one under it, 1 x 1 x 1
zox_tag(BlockBeehive);          // a beehive stood on the one under it, 1 x 1 x 1
zox_tag(BlockCauldron);         // a cauldron stood on the one under it, 1 x 1 x 1
zox_tag(BlockWeaponRack);       // a weapon rack stood on the one under it, 1 x 1 x 1
zox_tag(BlockSign);            // a sign stood on the ground on its stick, 1 x 1 x 1, words on its board (vodes/signs)
zox_tag(BlockSignMounted);     // one hung flat on a block's side, what a BlockSign is placed as there (BlockSideLink)
zox_tag(BlockTorch);           // a torch stood on the ground, 1 x 1 x 1, it gives off light and flames (BlockFire)
zox_tag(BlockTorchMounted);    // one leant from a block's side, what a BlockTorch is placed as there (BlockSideLink)
zox_tag(BlockMounted);         // held by a block's side, not the ground: no item of its own, it stays as that goes
zox_tag(BlockStairs);        // stairs, 1 x 1 x 1, walked up (its collider zox_block_stairs)
zox_tag(BlockWindow);        // a window, 1 x 1 x 1, a frame round see through glass, light passes it (BlockLightPass)
zox_tag(BlockFiller);
zox_tag(BlockGlowStone);
zox_tag(BlockGravity);
zox_tag(BlockSoil);
zox_tag(BlockSoilGrass);
zox_tag(BlockGrass);
zox_tag(BlockStone);
zox_tag(BlockOre);   // in the ground's stone (heights/sys/landfill.c), as often as its rarity tag says
zox_tag(BlockSand);
zox_tag(BlockSnow);   // high ground's top (heights/sys/landfill.c), over terrain_snow_height
zox_tag(BlockIce);    // water's top over terrain_snow_height, frozen (heights/sys/landfill.c)
zox_tag(BlockObsidian);
zox_tag(BlockBricks);
zox_tag(BlockFlower);
zox_tag(BlockRoad);
zox_tag(BlockFamilyLink);       // a block -> the one a biome picks it with (a grass -> its soil, leaves -> their wood)
zoxc_float2(BlockClimate);      // where it suits: degrees, moisture (a percent). Of its tag, a biome picks one near its own
zox_tag(BlockWater);
zox_tag(BlockWaterFlowing);
zox_tag(BlockOil);
zox_tag(LiquidLink);        // a flowing liquid's block to its source block
zox_tag(BlockInvinsible);
zoxc_byte(BlockGlow);       // its faces lit fully and drawn past white by this much (255: 4x), they bloom (doc/plans/hdr.md)
zox_tag(BlockCanGroup);
zox_tag(SingleTextureBlock);
zoxc_byte(BlockLightPass);   // 1 light passes it (water, minivoxes), 0 it stops light
#define block_light_pass_open 2  //  passes only while it's on (its chunk's ActiveOctree: a door and its filler, vodes/doors)
#define zox_water_level_source 8
zoxc_byte(BlockWaterLevel); // water's depth in eighths of a block (src/terrains/voxel/sys/water_flow.c): a source 8, flowing 7 to 1,
                            //  a flowing block's top is drawn at its level (chunks3 build_textured.c)
zoxc_byte(BlockLight);      // light a block gives off, 0 none (glow stone), it floods out of its sides
zoxc_byte3(BlockLightOffset); // where from, blocks from its base (a street lamp's head), turned with it; none: its base
zoxc_float3(BlockFire);     // flames rise from here, blocks from its middle, turned with it (vodes3/eve/fire.c)
zoxc_color(BlockFireColor); // theirs
zox_tag(BlockTableDirty);   // a realm's block indices changed, its saved chunks remap (chunks3/io/sys/block_table.c)
zoxc_byte(BlockModel);
zoxc_byte(BlockCollider); // zox_block_air | zox_block_solid | zox_block_open (solid unless switched on) | zox_block_stairs
zoxc_byte(BlockMaterial);  // zox_block_material_*: what a cube block's faces draw with, and a ChunkMaterial's blocks
zox_tag(BlocksDirty);
zox_tag(GenerateBlocks);  // a realm's own blocks to make: its work
zox_tag(BlocksTilemapUpdate);
zoxc_byte(BlockVoxOffset);
zoxc_byte(BlockIndex);      // NOTE: This includes Air in the index
zoxc_int3(BlockPosition);
zox_tag(BlockPointed);     // placed pointing any of 6 ways, the way its placer looked: its block data (block_pointing)
zox_tag(BlockFacing);      // a block a side placed facing its placer (a chest): its front, +z, to them, turned by its
                           //  block data (1 + its direction, as a bed's or door's base)
zoxc_int3(BlockSize);
zoxc_int2(BlockPosition2);
zoxc_int2(BlockSize2);
zoxc_byte3(VoxelLocalPosition);
zoxc_float(BlockScale);
zox_tag(BlockSideLink);     // a block -> the one it's placed as on a block's side, its front (+z) out from it (a sign, a sign hung)
zox_tag(BlockLink);
zox_tag(BlockPrefabLink);
zoxc_entities(BlockLinks)
zox_tag(BlockManagerLink);
zoxc_byte(InsideBlock);
zoxc_int3(InsideBlockPosition);
zoxc_double(InsideBlockTime);
zoxc_byte(InsideBlockLast);
zox_tag(BlockSoundTrigger);
zoxc_entity(BlockSound);        // Links Block to a Sound
zoxc_float2(BlockHealth);
zoxc_byte(BlockCrumble);      // how much it falls apart as it cracks: of 255, its cracked voxels gone (sand most)
zox_tag(BlockSmash);          // it smashes: a hit opens gaps in it, at no health it falls apart in pieces (vodes3/fun/smash.c),
                              //  dropping its drop entries (pickups/sys/drops.c), not itself; a block vox 1 x 1 x 1, hollow
zoxc_float(BlockFriction);    // its grip: a body standing on it gets this much of the ground's drag and push (GroundFriction,
                              //  terrain collision reads it), none: 1, ice under it
#include "queue.c"
zox_tag(InsideBlockDirty);    // entered a block (a non fragmenting event: observers, a cleanup removes it)

entity get_block_link(ecs* world, entity e) {
    return zox_get_link(world, e, BlockLink);
}

void zox_components_blocks(ecs *world) {
    zoxd_tag(Voxel);
    zoxd_tag(Block);
    zoxd_tag(BlockBaked);
    zoxd_tag(BlockVox);
    zoxd_tag(BlockDungeon);
    zoxd_tag(BlockWood);
    zoxd_tag(BlockLeaves);
    zoxd_tag(BlockBed);
    zoxd_tag(BlockChest);
    zoxd_tag(BlockDoor);
    zoxd_tag(BlockLamp);
    zoxd_tag(BlockTable);
    zoxd_tag(BlockTableLamp);
    zoxd_tag(BlockPotPlant);
    zoxd_tag(BlockBookshelf);
    zoxd_tag(BlockBarrel);
    zoxd_tag(BlockCrate);
    zoxd_tag(BlockClayPot);
    zoxd_tag(BlockAnvil);
    zoxd_tag(BlockHayBale);
    zoxd_tag(BlockWoodpile);
    zoxd_tag(BlockFlowerBox);
    zoxd_tag(BlockLanternPost);
    zoxd_tag(BlockBeehive);
    zoxd_tag(BlockCauldron);
    zoxd_tag(BlockWeaponRack);
    zoxd_tag(BlockSign);
    zoxd_tag(BlockSignMounted);
    zoxd_tag(BlockTorch);
    zoxd_tag(BlockTorchMounted);
    zoxd_tag(BlockMounted);
    zoxd_tag(BlockStairs);
    zoxd_tag(BlockWindow);
    zoxd_tag(BlockFiller);
    zoxd_tag(BlockGlowStone);
    zoxd_tag(BlockGravity);
    zoxd_tag(BlockSoil);
    zoxd_tag(BlockSoilGrass);
    zoxd_tag(BlockGrass);
    zoxd_tag(BlockStone);
    zoxd_tag(BlockOre);
    zoxd_tag(BlockSand);
    zoxd_tag(BlockSnow);
    zoxd_tag(BlockIce);
    zoxd_tag(BlockObsidian);
    zoxd_tag(BlockBricks);
    zoxd_tag(BlockFlower);
    zoxd_tag(BlockRoad);
    zoxd_nf_link(BlockFamilyLink);
    zoxd_float2(BlockClimate);
    zoxd_tag(BlockWater);
    zoxd_tag(BlockWaterFlowing);
    zoxd_tag(BlockOil);
    zoxd_nf_link(LiquidLink);
    zoxd_tag(BlockInvinsible);
    zoxd_byte(BlockGlow);
    zoxd_tag(BlockCanGroup);
    zoxd_tag(BlockSoundTrigger);
    zoxd_nf_tag(SingleTextureBlock);
    zoxd_byte(BlockLightPass);
    zoxd_byte(BlockWaterLevel);
    zoxd_byte(BlockLight);
    zoxd_byte3(BlockLightOffset);
    zoxd_float3(BlockFire);
    zoxd_color(BlockFireColor);
    zoxd_tag(BlockTableDirty);
    zoxd_byte(BlockModel);
    zoxd_byte(BlockCollider);
    zoxd_byte(BlockMaterial);
    zoxd_byte(BlockVoxOffset);
    zoxd_byte(BlockIndex);
    zoxd_byte(InsideBlock);
    zoxd_tag(BlocksDirty);
    zoxd_tag_event(GenerateBlocks);
    zoxd_tag(BlocksTilemapUpdate);
    zoxd_byte3(VoxelLocalPosition);
    zoxd_int2(BlockPosition2);
    zoxd_int2(BlockSize2);
    zoxd_int3(BlockPosition);
    zoxd_tag(BlockPointed);
    zoxd_tag(BlockFacing);
    zoxd_int3(BlockSize);
    zoxd_int3(InsideBlockPosition);
    zoxd_float(BlockScale);
    zoxd_double(InsideBlockTime);
    zoxd_byte(InsideBlockLast);
    zoxd_float2(BlockHealth);
    zoxd_byte(BlockCrumble);
    zoxd_tag(BlockSmash);
    zoxd_float(BlockFriction);
    zoxd_nf_link(BlockSideLink);
    zoxd_nf_link(BlockLink);
    zoxd_nf_link(BlockPrefabLink);
    zoxd_nf_link(BlockManagerLink);
    zoxd_entity(BlockSound);
    zoxd_entities(BlockLinks);
    zoxd_queue(BlockDamageQueue);
    zoxd_nf_tag(InsideBlockDirty);
}
