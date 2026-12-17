// a block kind's graph, built once (spawn_block_graphs), each block's vox run on it (set_block_vox_graph): its
//  settings its vox's own components (doc/plans/block_vox_nodes.md)
//  - a block passes its kind's (block_graph_bricks..)
entity block_graph_soil = 0;
entity block_graph_blended = 0;
entity block_graph_rubble = 0;
entity block_graph_debris = 0;
entity block_graph_noisey = 0;
entity block_graph_bricks = 0;
entity block_graph_wood = 0;
entity block_graph_flowers = 0;
entity block_graph_road = 0;
entity block_graph_sand = 0;
entity block_graph_bed = 0;
entity block_graph_door = 0;
entity block_graph_lamp = 0;
entity block_graph_chest = 0;
entity block_graph_table = 0;
entity block_graph_table_lamp = 0;
entity block_graph_pot_plant = 0;
entity block_graph_bookshelf = 0;
entity block_graph_barrel = 0;
entity block_graph_crate = 0;
entity block_graph_anvil = 0;
entity block_graph_hay_bale = 0;
entity block_graph_woodpile = 0;
entity block_graph_flower_box = 0;
entity block_graph_lantern_post = 0;
entity block_graph_beehive = 0;
entity block_graph_cauldron = 0;
entity block_graph_stairs = 0;
entity block_graph_window = 0;
entity block_graph_stone = 0;
entity block_graph_leaves = 0;
entity block_graph_ore = 0;

static entity block_graph_node(ecs* world, entity* last, entity kind) {
    const entity e = spawn_node_model(world, prefab_node_model, kind);
    if (*last) {
        new_link_single_node(world, *last, e);
    }
    *last = e;
    // its end: the vox's ChunkSize its cube (EndCubeSize), its mesh centred on its block, not on its voxels' bounds
    //  (grass, flowers and debris floated over their block's bottom)
    if (kind == zox_id(ModelEndNode)) {
        zox_add(e, EndCubeSize);
    }
    return e;
}




// a graph of nodes of kinds, one after another; nodes, if given, gets them: their settings (Count, ShadeSorted)
static entity block_graph(ecs* world, const char* name, const entity* kinds, byte count, entity* nodes) {
    entity last = 0, first = 0;
    for (byte i = 0; i < count; i++) {
        const entity e = block_graph_node(world, &last, kinds[i]);
        first = first ? first : e;
        if (nodes) {
            nodes[i] = e;
        }
        if (kinds[i] == zox_id(ModelShadesNode)) {
            zox_add(e, ShadeSorted);   // darkest first: the nodes after shade lighter and darker along it
        }
    }
    return spawn_model_graph(world, 0, name, first);
}

// dirt (VRegions 0: no voronoi): layered, pebbles and roots in it, lit from above
entity spawn_block_graph_soil(ecs* world) {
    entity nodes[10];
    const entity kinds[] = { zox_id(ModelShadesNode), zox_id(ModelVoronoiNode), zox_id(ModelNoiseNode),
        zox_id(ModelStrataNode), zox_id(ModelPebblesNode), zox_id(ModelRootsNode), zox_id(ModelGrainNode),
        zox_id(ModelSunNode), zox_id(ModelOutlineNode), zox_id(ModelEndNode) };
    const entity graph = block_graph(world, "block soil", kinds, sizeof(kinds) / sizeof(entity), nodes);
    zox_setv(nodes[4], Count, 10);
    return graph;
}

// stone (VRegions: cracked into regions), layered, lit from above
entity spawn_block_graph_stone(ecs* world) {
    const entity kinds[] = { zox_id(ModelShadesNode), zox_id(ModelVoronoiNode), zox_id(ModelNoiseNode),
        zox_id(ModelStrataNode), zox_id(ModelGrainNode), zox_id(ModelSunNode), zox_id(ModelOutlineNode),
        zox_id(ModelEndNode) };
    return block_graph(world, "block stone", kinds, sizeof(kinds) / sizeof(entity), 0);
}

// an ore: stone, then the ore's shades (SecondaryColor) in veins through it, more and glinting as it's rarer (its
//  vox's rarity tag)
entity spawn_block_graph_ore(ecs* world) {
    entity nodes[10];
    const entity kinds[] = { zox_id(ModelShadesNode), zox_id(ModelVoronoiNode), zox_id(ModelNoiseNode),
        zox_id(ModelStrataNode), zox_id(ModelGrainNode), zox_id(ModelSunNode), zox_id(ModelShadesNode),
        zox_id(ModelVeinsNode), zox_id(ModelOutlineNode), zox_id(ModelEndNode) };
    const entity graph = block_graph(world, "block ore", kinds, sizeof(kinds) / sizeof(entity), nodes);
    zox_add(nodes[6], ShadeSecondary);
    zox_setv(nodes[6], NodeGlow, 50);   // the veins glow a little, more as they're rarer
    return graph;
}

// leaves: clumps (VRegions), gaps eaten into the sides, lit from above
entity spawn_block_graph_leaves(ecs* world) {
    const entity kinds[] = { zox_id(ModelShadesNode), zox_id(ModelVoronoiNode), zox_id(ModelNoiseNode),
        zox_id(ModelErodeNode), zox_id(ModelGrainNode), zox_id(ModelSunNode), zox_id(ModelOutlineNode),
        zox_id(ModelEndNode) };
    return block_graph(world, "block leaves", kinds, sizeof(kinds) / sizeof(entity), 0);
}

// a crumbling block: layered, eaten into its sides
entity spawn_block_graph_noisey(ecs* world) {
    const entity kinds[] = { zox_id(ModelShadesNode), zox_id(ModelNoiseNode), zox_id(ModelStrataNode),
        zox_id(ModelErodeNode), zox_id(ModelSunNode), zox_id(ModelOutlineNode), zox_id(ModelEndNode) };
    return block_graph(world, "block noisey", kinds, sizeof(kinds) / sizeof(entity), 0);
}

// a ramp's waves, grain, a few darker stones, lit from above
entity spawn_block_graph_sand(ecs* world) {
    entity nodes[7];
    const entity kinds[] = { zox_id(ModelRampNode), zox_id(ModelFieldNode), zox_id(ModelGrainNode),
        zox_id(ModelPebblesNode), zox_id(ModelSunNode), zox_id(ModelOutlineNode), zox_id(ModelEndNode) };
    const entity graph = block_graph(world, "block sand", kinds, sizeof(kinds) / sizeof(entity), nodes);
    zox_setv(nodes[3], Count, 2);
    return graph;
}

// soil (SecondaryColor) as dirt, then a grass band over it lit from above, a dark seam between
entity spawn_block_graph_blended(ecs* world) {
    entity nodes[13];
    const entity kinds[] = { zox_id(ModelShadesNode), zox_id(ModelVoronoiNode), zox_id(ModelNoiseNode),
        zox_id(ModelStrataNode), zox_id(ModelPebblesNode), zox_id(ModelRootsNode), zox_id(ModelShadesNode),
        zox_id(ModelLayerNode), zox_id(ModelGrainNode), zox_id(ModelSunNode), zox_id(ModelBorderNode),
        zox_id(ModelOutlineNode), zox_id(ModelEndNode) };
    const entity graph = block_graph(world, "block blended", kinds, sizeof(kinds) / sizeof(entity), nodes);
    zox_add(nodes[0], ShadeSecondary);
    zox_add(nodes[4], ShadeSecondary);     // its stones from the soil's colour
    zox_setv(nodes[4], Count, 3);
    return graph;
}

// shades, the dark its mortar colour (SecondaryColor), staggered cells (CellGrid), outline
entity spawn_block_graph_bricks(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelShadesNode));
    block_graph_node(world, &last, zox_id(ModelDarkNode));
    const entity cells = block_graph_node(world, &last, zox_id(ModelCellsNode));
    zox_setv(cells, CellGrid, ((byte3) { 4, 8, 4 }));
    block_graph_node(world, &last, zox_id(ModelOutlineNode));
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block bricks", first);
}

// shades, growth rings (its ends), bark (its 4 sides), outline
entity spawn_block_graph_wood(ecs* world) {
    const entity kinds[] = { zox_id(ModelShadesNode), zox_id(ModelGrowthRingsNode), zox_id(ModelBarkNode),
        zox_id(ModelOutlineNode), zox_id(ModelEndNode) };
    return block_graph(world, "block wood", kinds, sizeof(kinds) / sizeof(entity), 0);
}

// shades, tufts, outline: tall grass
entity spawn_block_graph_rubble(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelShadesNode));
    block_graph_node(world, &last, zox_id(ModelTuftsNode));
    block_graph_node(world, &last, zox_id(ModelOutlineNode));
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block rubble", first);
}

// shades, piles of small stones on the floor: debris (no outline: it isn't a cube)
entity spawn_block_graph_debris(ecs* world) {
    const entity kinds[] = { zox_id(ModelShadesNode), zox_id(ModelRubbleNode), zox_id(ModelFallNode),
        zox_id(ModelEndNode) };
    return block_graph(world, "block debris", kinds, sizeof(kinds) / sizeof(entity), 0);
}

// shades, cells (cobbles: a tone each, the dark between), outline
entity spawn_block_graph_road(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelShadesNode));
    const entity cells = block_graph_node(world, &last, zox_id(ModelCellsNode));
    zox_setv(cells, CellGrid, ((byte3) { 3, 4, 3 }));
    block_graph_node(world, &last, zox_id(ModelOutlineNode));
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block road", first);
}

// shades, hue (the upper half: petals), stems (no outline: it isn't a cube)
entity spawn_block_graph_flowers(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelShadesNode));
    block_graph_node(world, &last, zox_id(ModelHueNode));
    block_graph_node(world, &last, zox_id(ModelStemsNode));
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block flowers", first);
}

// furniture (doc/plans/block_vox_nodes.md): a palette colour a node, then a box a node in u, a 16th of a block, its
//  cube blocks a side (bed and door 2, lamp 4, chest, table, table lamp, stairs and window 1)
static void block_graph_tint(ecs* world, entity* last, float brightness) {
    const entity e = block_graph_node(world, last, zox_id(ModelTintNode));
    zox_setv(e, Brightness, brightness);
}

static void block_graph_swatch(ecs* world, entity* last, color c, byte glow) {
    const entity e = block_graph_node(world, last, zox_id(ModelSwatchNode));
    zox_setv(e, Color, c);
    if (glow) {
        zox_setv(e, NodeGlow, glow);
    }
}

// a box of voxel: its corner (position) and its size, not two corners; inside the block's 16 cubed
static void block_graph_box(ecs* world, entity* last, byte blocks, byte3 position, byte3 size, byte voxel) {
    const entity e = block_graph_node(world, last, zox_id(ModelBlockBoxNode));
    zox_setv(e, NodeBlocks, blocks);
    zox_setv(e, Shape3Position, position);
    zox_setv(e, Shape3Size, size);
    zox_setv(e, NodeVoxel, voxel);
}

// a bed's and a door's: the wood, its dark, a sheet, a pillow, a blanket the wood's complement, a metal
static entity block_graph_wood_palette(ecs* world, entity* last) {
    const entity first = block_graph_node(world, last, zox_id(ModelTintNode));
    block_graph_tint(world, last, fracture_dark_multiplier);
    block_graph_swatch(world, last, (color) { 225, 222, 210, 255 }, 0);
    block_graph_swatch(world, last, (color) { 245, 243, 235, 255 }, 0);
    const entity blanket = block_graph_node(world, last, zox_id(ModelTintNode));
    zox_add(blanket, HueComplement);
    block_graph_swatch(world, last, (color) { 150, 150, 160, 255 }, 0);
    return first;
}

// 2 x 1 x 1 blocks along x: legs, frame, headboard, footboard, mattress, pillow, blanket and its fold
entity spawn_block_graph_bed(ecs* world) {
    entity last = 0;
    const entity first = block_graph_wood_palette(world, &last);
    for (byte i = 0; i < 4; i++) {
        block_graph_box(world, &last, 2, (byte3) { i & 1 ? 30 : 0, 0, i & 2 ? 14 : 0 }, byte3_single(2), furniture_wood_dark);
    }
    block_graph_box(world, &last, 2, (byte3) { 0, 2, 0 }, (byte3) { 32, 3, 16 }, furniture_wood);
    block_graph_box(world, &last, 2, (byte3) { 0, 2, 0 }, (byte3) { 1, 10, 16 }, furniture_wood_dark);
    block_graph_box(world, &last, 2, (byte3) { 31, 2, 0 }, (byte3) { 1, 6, 16 }, furniture_wood_dark);
    block_graph_box(world, &last, 2, (byte3) { 1, 5, 1 }, (byte3) { 30, 3, 14 }, furniture_sheet);
    block_graph_box(world, &last, 2, (byte3) { 2, 8, 3 }, (byte3) { 5, 2, 10 }, furniture_pillow);
    block_graph_box(world, &last, 2, (byte3) { 9, 8, 1 }, (byte3) { 22, 1, 14 }, furniture_blanket);
    block_graph_box(world, &last, 2, (byte3) { 9, 9, 1 }, (byte3) { 2, 1, 14 }, furniture_sheet);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block bed", first);
}

// 1 x 2 x 1 blocks, thin in z: planks every other one darker, braces proud of them, a handle through
entity spawn_block_graph_door(ecs* world) {
    entity last = 0;
    const entity first = block_graph_wood_palette(world, &last);
    for (byte i = 0; i < 4; i++) {
        block_graph_box(world, &last, 2, (byte3) { 4 * i, 0, 2 }, (byte3) { 4, 32, 2 }, i & 1 ? furniture_wood_dark : furniture_wood);
    }
    const byte braces[] = { 3, 15, 27 };
    for (byte i = 0; i < 3; i++) {
        block_graph_box(world, &last, 2, (byte3) { 0, braces[i], 1 }, (byte3) { 16, 2, 4 }, furniture_wood_dark);
    }
    block_graph_box(world, &last, 2, (byte3) { 12, 11, 0 }, (byte3) { 2, 2, 6 }, furniture_metal);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block door", first);
}

// in a cube 4 blocks a side: the dark metal (its Color), a lighter, a glowing glass; a plinth, a pole, a lantern of
//  glass, a post at each of its corners, a cap and a knob
entity spawn_block_graph_lamp(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_tint(world, &last, 1.6f);
    block_graph_swatch(world, &last, (color) { 255, 226, 150, 255 }, 255);
    block_graph_box(world, &last, 4, (byte3) { 4, 0, 4 }, (byte3) { 8, 2, 8 }, lamp_metal_dark);
    block_graph_box(world, &last, 4, (byte3) { 6, 2, 6 }, (byte3) { 4, 2, 4 }, lamp_metal);
    block_graph_box(world, &last, 4, (byte3) { 7, 4, 7 }, (byte3) { 2, 36, 2 }, lamp_metal_dark);
    block_graph_box(world, &last, 4, (byte3) { 5, 40, 5 }, (byte3) { 6, 1, 6 }, lamp_metal);
    block_graph_box(world, &last, 4, (byte3) { 5, 41, 5 }, (byte3) { 6, 5, 6 }, lamp_glow);
    for (byte i = 0; i < 4; i++) {
        block_graph_box(world, &last, 4, (byte3) { i & 1 ? 10 : 5, 41, i & 2 ? 10 : 5 }, (byte3) { 1, 5, 1 }, lamp_metal_dark);
    }
    block_graph_box(world, &last, 4, (byte3) { 4, 46, 4 }, (byte3) { 8, 1, 8 }, lamp_metal_dark);
    block_graph_box(world, &last, 4, (byte3) { 6, 47, 6 }, (byte3) { 4, 1, 4 }, lamp_metal_dark);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block lamp", first);
}

// a block, its front +z: the wood, its dark, gold; planks every other one darker, a lid, bands over it, its rim (at
//  chest_lid_y, where chest_mask_part splits it), gold corners at its feet and a latch
entity spawn_block_graph_chest(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_tint(world, &last, fracture_dark_multiplier);
    block_graph_swatch(world, &last, (color) { 222, 178, 58, 255 }, 0);
    for (byte i = 0; i < 3; i++) {
        block_graph_box(world, &last, 1, (byte3) { 1, 3 * i, 2 }, (byte3) { 14, 3, 12 }, i & 1 ? chest_wood_dark : chest_wood);
    }
    block_graph_box(world, &last, 1, (byte3) { 1, 9, 2 }, (byte3) { 14, 4, 12 }, chest_wood);
    block_graph_box(world, &last, 1, (byte3) { 2, 13, 3 }, (byte3) { 12, 1, 10 }, chest_wood);
    block_graph_box(world, &last, 1, (byte3) { 3, 0, 1 }, (byte3) { 2, 14, 14 }, chest_wood_dark);
    block_graph_box(world, &last, 1, (byte3) { 11, 0, 1 }, (byte3) { 2, 14, 14 }, chest_wood_dark);
    block_graph_box(world, &last, 1, (byte3) { 0, chest_lid_y - 1, 1 }, (byte3) { 16, 1, 14 }, chest_wood_dark);
    for (byte i = 0; i < 4; i++) {
        block_graph_box(world, &last, 1, (byte3) { i & 1 ? 14 : 0, 0, i & 2 ? 13 : 1 }, byte3_single(2), chest_gold);
    }
    block_graph_box(world, &last, 1, (byte3) { 7, 6, 14 }, (byte3) { 2, 4, 1 }, chest_gold);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block chest", first);
}

// a block: four legs, a drawer under its top, a knob on its front (+z)
entity spawn_block_graph_table(ecs* world) {
    entity last = 0;
    const entity first = block_graph_wood_palette(world, &last);
    for (byte i = 0; i < 4; i++) {
        block_graph_box(world, &last, 1, (byte3) { i & 1 ? 12 : 2, 0, i & 2 ? 12 : 2 }, (byte3) { 2, 14, 2 }, furniture_wood_dark);
    }
    block_graph_box(world, &last, 1, (byte3) { 3, 9, 3 }, (byte3) { 10, 5, 11 }, furniture_wood_dark);
    block_graph_box(world, &last, 1, (byte3) { 1, 14, 1 }, (byte3) { 14, 2, 14 }, furniture_wood);
    block_graph_box(world, &last, 1, (byte3) { 7, 11, 14 }, (byte3) { 2, 1, 1 }, furniture_metal);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block table", first);
}

// a block, stood on the one under it: the dark metal (its Color), a lighter, a glowing shade; a foot, a stem, the
//  shade, a cap
entity spawn_block_graph_table_lamp(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_tint(world, &last, 1.6f);
    block_graph_swatch(world, &last, (color) { 255, 226, 150, 255 }, 255);
    block_graph_box(world, &last, 1, (byte3) { 5, 0, 5 }, (byte3) { 6, 1, 6 }, lamp_metal_dark);
    block_graph_box(world, &last, 1, (byte3) { 7, 1, 7 }, (byte3) { 2, 5, 2 }, lamp_metal);
    block_graph_box(world, &last, 1, (byte3) { 4, 6, 4 }, (byte3) { 8, 6, 8 }, lamp_glow);
    block_graph_box(world, &last, 1, (byte3) { 5, 12, 5 }, (byte3) { 6, 1, 6 }, lamp_metal_dark);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block table lamp", first);
}

// a block, stood on the one under it: a pot (its Color), its soil, leaves in two greens
entity spawn_block_graph_pot_plant(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, &last, (color) { 92, 64, 40, 255 }, 0);
    block_graph_swatch(world, &last, (color) { 86, 160, 64, 255 }, 0);
    block_graph_swatch(world, &last, (color) { 44, 104, 40, 255 }, 0);
    block_graph_box(world, &last, 1, (byte3) { 5, 0, 5 }, (byte3) { 6, 1, 6 }, pot_clay);
    block_graph_box(world, &last, 1, (byte3) { 4, 1, 4 }, (byte3) { 8, 5, 8 }, pot_clay);
    block_graph_box(world, &last, 1, (byte3) { 3, 6, 3 }, (byte3) { 10, 1, 10 }, pot_clay);
    block_graph_box(world, &last, 1, (byte3) { 4, 6, 4 }, (byte3) { 8, 1, 8 }, pot_soil);
    block_graph_box(world, &last, 1, (byte3) { 7, 7, 7 }, (byte3) { 2, 3, 2 }, pot_leaf_dark);
    block_graph_box(world, &last, 1, (byte3) { 4, 10, 4 }, (byte3) { 8, 3, 8 }, pot_leaf);
    block_graph_box(world, &last, 1, (byte3) { 5, 13, 5 }, (byte3) { 6, 2, 6 }, pot_leaf_dark);
    block_graph_box(world, &last, 1, (byte3) { 2, 9, 6 }, (byte3) { 3, 2, 4 }, pot_leaf);
    block_graph_box(world, &last, 1, (byte3) { 11, 9, 6 }, (byte3) { 3, 2, 4 }, pot_leaf);
    block_graph_box(world, &last, 1, (byte3) { 6, 9, 2 }, (byte3) { 4, 2, 3 }, pot_leaf_dark);
    block_graph_box(world, &last, 1, (byte3) { 6, 9, 11 }, (byte3) { 4, 2, 3 }, pot_leaf_dark);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block pot plant", first);
}

// a block, stood on the one under it: a wooden frame, rows of books standing on its bottom and its shelf
entity spawn_block_graph_bookshelf(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, &last, (color) { 150, 60, 50, 255 }, 0);   // a book's red
    block_graph_swatch(world, &last, (color) { 60, 90, 150, 255 }, 0);  // a book's blue
    block_graph_swatch(world, &last, (color) { 80, 130, 60, 255 }, 0);  // a book's green
    block_graph_box(world, &last, 1, byte3_zero, (byte3) { 16, 2, 16 }, bookshelf_wood);
    block_graph_box(world, &last, 1, (byte3) { 0, 14, 0 }, (byte3) { 16, 2, 16 }, bookshelf_wood);
    block_graph_box(world, &last, 1, (byte3) { 0, 2, 0 }, (byte3) { 16, 12, 2 }, bookshelf_wood);
    block_graph_box(world, &last, 1, (byte3) { 0, 2, 2 }, (byte3) { 2, 12, 14 }, bookshelf_wood);
    block_graph_box(world, &last, 1, (byte3) { 14, 2, 2 }, (byte3) { 2, 12, 14 }, bookshelf_wood);
    block_graph_box(world, &last, 1, (byte3) { 2, 8, 2 }, (byte3) { 12, 1, 14 }, bookshelf_wood);
    const byte books[] = { bookshelf_book_red, bookshelf_book_blue, bookshelf_book_green };
    for (byte i = 0; i < 6; i++) {
        block_graph_box(world, &last, 1, (byte3) { 2 + 2 * i, 2, 4 }, (byte3) { 2, 6, 10 }, books[i % 3]);
        block_graph_box(world, &last, 1, (byte3) { 2 + 2 * i, 9, 4 }, (byte3) { 2, 5, 10 }, books[(i + 1) % 3]);
    }
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block bookshelf", first);
}

// a block: staves of wood as a rounded column (wider in the middle), two dark metal hoops, a lid on top
entity spawn_block_graph_barrel(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, &last, (color) { 70, 70, 75, 255 }, 0);    // a hoop's dark metal
    block_graph_box(world, &last, 1, (byte3) { 2, 0, 2 }, (byte3) { 12, 5, 12 }, barrel_wood);
    block_graph_box(world, &last, 1, (byte3) { 1, 5, 1 }, (byte3) { 14, 5, 14 }, barrel_wood);
    block_graph_box(world, &last, 1, (byte3) { 2, 10, 2 }, (byte3) { 12, 4, 12 }, barrel_wood);
    block_graph_box(world, &last, 1, (byte3) { 1, 2, 1 }, (byte3) { 14, 2, 14 }, barrel_hoop);
    block_graph_box(world, &last, 1, (byte3) { 1, 10, 1 }, (byte3) { 14, 2, 14 }, barrel_hoop);
    block_graph_box(world, &last, 1, (byte3) { 1, 14, 1 }, (byte3) { 14, 2, 14 }, barrel_wood);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block barrel", first);
}

// a block: a full wooden box, darker planks along its 12 edges, flush diagonal braces on each face
entity spawn_block_graph_crate(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, &last, (color) { 92, 64, 40, 255 }, 0);    // the planks' dark brown
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 0 }, (byte3) { 16, 16, 16 }, crate_wood);
    // planks along the cube's 12 edges, 2 voxels thick
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 0 }, (byte3) { 16, 2, 2 }, crate_plank);
    block_graph_box(world, &last, 1, (byte3) { 0, 14, 0 }, (byte3) { 16, 2, 2 }, crate_plank);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 14 }, (byte3) { 16, 2, 2 }, crate_plank);
    block_graph_box(world, &last, 1, (byte3) { 0, 14, 14 }, (byte3) { 16, 2, 2 }, crate_plank);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 0 }, (byte3) { 2, 16, 2 }, crate_plank);
    block_graph_box(world, &last, 1, (byte3) { 14, 0, 0 }, (byte3) { 2, 16, 2 }, crate_plank);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 14 }, (byte3) { 2, 16, 2 }, crate_plank);
    block_graph_box(world, &last, 1, (byte3) { 14, 0, 14 }, (byte3) { 2, 16, 2 }, crate_plank);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 0 }, (byte3) { 2, 2, 16 }, crate_plank);
    block_graph_box(world, &last, 1, (byte3) { 14, 0, 0 }, (byte3) { 2, 2, 16 }, crate_plank);
    block_graph_box(world, &last, 1, (byte3) { 0, 14, 0 }, (byte3) { 2, 2, 16 }, crate_plank);
    block_graph_box(world, &last, 1, (byte3) { 14, 14, 0 }, (byte3) { 2, 2, 16 }, crate_plank);
    // a stepped diagonal brace on each face, flush with it
    for (byte i = 0; i < 4; i++) {
        const byte a = 2 + 3 * i;
        block_graph_box(world, &last, 1, (byte3) { a, a, 0 }, (byte3) { 3, 3, 1 }, crate_plank);
        block_graph_box(world, &last, 1, (byte3) { a, a, 15 }, (byte3) { 3, 3, 1 }, crate_plank);
        block_graph_box(world, &last, 1, (byte3) { 0, a, a }, (byte3) { 1, 3, 3 }, crate_plank);
        block_graph_box(world, &last, 1, (byte3) { 15, a, a }, (byte3) { 1, 3, 3 }, crate_plank);
        block_graph_box(world, &last, 1, (byte3) { a, 0, a }, (byte3) { 3, 1, 3 }, crate_plank);
        block_graph_box(world, &last, 1, (byte3) { a, 15, a }, (byte3) { 3, 1, 3 }, crate_plank);
    }
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block crate", first);
}

// a block: dark iron, a wide foot, a narrow waist, a long top with a horn stepping out of its end
entity spawn_block_graph_anvil(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, &last, (color) { 70, 70, 75, 255 }, 0);    // the iron's dark grey
    block_graph_box(world, &last, 1, (byte3) { 2, 0, 4 }, (byte3) { 12, 3, 8 }, anvil_iron);     // the foot
    block_graph_box(world, &last, 1, (byte3) { 5, 3, 6 }, (byte3) { 6, 5, 4 }, anvil_iron);     // the waist
    block_graph_box(world, &last, 1, (byte3) { 0, 8, 4 }, (byte3) { 16, 4, 8 }, anvil_iron);    // the top
    block_graph_box(world, &last, 1, (byte3) { 13, 10, 12 }, (byte3) { 3, 2, 4 }, anvil_iron);  // the horn
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block anvil", first);
}

// a block: a straw bale, two darker twine bands wrapped round it
entity spawn_block_graph_hay_bale(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, &last, (color) { 120, 85, 40, 255 }, 0);    // the twine's dark brown
    block_graph_box(world, &last, 1, byte3_zero, (byte3) { 16, 14, 16 }, hay_straw);
    block_graph_box(world, &last, 1, (byte3) { 4, 0, 0 }, (byte3) { 1, 14, 16 }, hay_twine);
    block_graph_box(world, &last, 1, (byte3) { 11, 0, 0 }, (byte3) { 1, 14, 16 }, hay_twine);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block hay bale", first);
}

// a block: logs lying along x, three rows of 4, 3 and 2, each row offset 2 on z so its logs nest in the ones
//  under it, each log's end faces lighter than its bark
entity spawn_block_graph_woodpile(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, &last, (color) { 200, 165, 110, 255 }, 0);    // the log ends' light wood
    // the bottom row, 4 logs
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 0 }, (byte3) { 16, 4, 4 }, woodpile_bark);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 0 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 15, 0, 0 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 4 }, (byte3) { 16, 4, 4 }, woodpile_bark);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 4 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 15, 0, 4 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 8 }, (byte3) { 16, 4, 4 }, woodpile_bark);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 8 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 15, 0, 8 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 12 }, (byte3) { 16, 4, 4 }, woodpile_bark);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 12 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 15, 0, 12 }, (byte3) { 1, 4, 4 }, woodpile_end);
    // the middle row, 3 logs, offset 2 on z so they nest in the gaps below
    block_graph_box(world, &last, 1, (byte3) { 0, 4, 2 }, (byte3) { 16, 4, 4 }, woodpile_bark);
    block_graph_box(world, &last, 1, (byte3) { 0, 4, 2 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 15, 4, 2 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 0, 4, 6 }, (byte3) { 16, 4, 4 }, woodpile_bark);
    block_graph_box(world, &last, 1, (byte3) { 0, 4, 6 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 15, 4, 6 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 0, 4, 10 }, (byte3) { 16, 4, 4 }, woodpile_bark);
    block_graph_box(world, &last, 1, (byte3) { 0, 4, 10 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 15, 4, 10 }, (byte3) { 1, 4, 4 }, woodpile_end);
    // the top row, 2 logs
    block_graph_box(world, &last, 1, (byte3) { 0, 8, 4 }, (byte3) { 16, 4, 4 }, woodpile_bark);
    block_graph_box(world, &last, 1, (byte3) { 0, 8, 4 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 15, 8, 4 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 0, 8, 8 }, (byte3) { 16, 4, 4 }, woodpile_bark);
    block_graph_box(world, &last, 1, (byte3) { 0, 8, 8 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 15, 8, 8 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block woodpile", first);
}

// a block: a wooden trough (its Color) on the one under it, soil in it, four flowers: a stem, a head on it
entity spawn_block_graph_flower_box(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, &last, (color) { 92, 64, 40, 255 }, 0);    // the soil's dark brown
    block_graph_swatch(world, &last, (color) { 86, 160, 64, 255 }, 0);   // the stems' green
    block_graph_swatch(world, &last, (color) { 215, 115, 160, 255 }, 0); // the petals' pink
    // the trough, its wood the block's color
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 4 }, (byte3) { 16, 6, 8 }, flowerbox_wood);
    block_graph_box(world, &last, 1, (byte3) { 1, 5, 5 }, (byte3) { 14, 1, 6 }, flowerbox_soil);
    // the four flowers: a stem, a head on it
    const byte stems[] = { 2, 6, 10, 13 };
    for (byte i = 0; i < 4; i++) {
        const byte x = stems[i];
        block_graph_box(world, &last, 1, (byte3) { x, 6, 7 }, (byte3) { 1, 4, 1 }, flowerbox_leaf);
        block_graph_box(world, &last, 1, (byte3) { x - 1, 10, 6 }, (byte3) { 3, 2, 3 }, flowerbox_petal);
    }
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block flower box", first);
}

// a block: a wooden post (its Color) on the one under it, a glowing glass lantern on it, a metal cap on top
entity spawn_block_graph_lantern_post(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, &last, (color) { 70, 70, 75, 255 }, 0);     // the metal's dark grey
    block_graph_swatch(world, &last, (color) { 255, 226, 150, 255 }, 255); // the glass's warm yellow glow
    // the post, its wood the block's color
    block_graph_box(world, &last, 1, (byte3) { 7, 0, 7 }, (byte3) { 2, 12, 2 }, lantern_post);
    // the lantern: its glass, a metal bar at each of its corners
    block_graph_box(world, &last, 1, (byte3) { 5, 12, 5 }, (byte3) { 6, 3, 6 }, lantern_glow);
    for (byte i = 0; i < 4; i++) {
        block_graph_box(world, &last, 1, (byte3) { i & 1 ? 10 : 5, 12, i & 2 ? 10 : 5 }, (byte3) { 1, 3, 1 }, lantern_metal);
    }
    block_graph_box(world, &last, 1, (byte3) { 5, 15, 5 }, (byte3) { 6, 1, 6 }, lantern_metal);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block lantern post", first);
}

// a block: a wooden stand (its Color), three stacked boxes, dark lines between them, a roof, an entrance slot
entity spawn_block_graph_beehive(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, &last, (color) { 245, 226, 130, 255 }, 0); // the boxes' pale yellow
    block_graph_swatch(world, &last, (color) { 25, 22, 18, 255 }, 0);    // the entrance's near black
    // the stand, its wood the block's color
    block_graph_box(world, &last, 1, (byte3) { 3, 0, 3 }, (byte3) { 10, 3, 10 }, hive_wood);
    // the three boxes, a darker line between each pair
    block_graph_box(world, &last, 1, (byte3) { 2, 3, 2 }, (byte3) { 12, 4, 12 }, hive_box);
    block_graph_box(world, &last, 1, (byte3) { 2, 7, 2 }, (byte3) { 12, 4, 12 }, hive_box);
    block_graph_box(world, &last, 1, (byte3) { 2, 11, 2 }, (byte3) { 12, 3, 12 }, hive_box);
    block_graph_box(world, &last, 1, (byte3) { 2, 6, 2 }, (byte3) { 12, 1, 12 }, hive_wood);
    block_graph_box(world, &last, 1, (byte3) { 2, 10, 2 }, (byte3) { 12, 1, 12 }, hive_wood);
    // the roof over it all, the entrance slot at its front
    block_graph_box(world, &last, 1, (byte3) { 1, 14, 1 }, (byte3) { 14, 2, 14 }, hive_wood);
    block_graph_box(world, &last, 1, (byte3) { 6, 3, 1 }, (byte3) { 4, 1, 1 }, hive_dark);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block beehive", first);
}

// a block: three short legs (its Color), the pot's two stacked boxes, a rim, a glowing brew on top
entity spawn_block_graph_cauldron(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, &last, (color) { 120, 220, 80, 255 }, 255); // the brew's bright green glow
    // the three legs, its iron the block's color
    block_graph_box(world, &last, 1, (byte3) { 3, 0, 3 }, (byte3) { 2, 2, 2 }, cauldron_iron);
    block_graph_box(world, &last, 1, (byte3) { 11, 0, 3 }, (byte3) { 2, 2, 2 }, cauldron_iron);
    block_graph_box(world, &last, 1, (byte3) { 7, 0, 11 }, (byte3) { 2, 2, 2 }, cauldron_iron);
    // the pot's body, its rim, the brew's surface over it
    block_graph_box(world, &last, 1, (byte3) { 2, 2, 2 }, (byte3) { 12, 8, 12 }, cauldron_iron);
    block_graph_box(world, &last, 1, (byte3) { 1, 4, 1 }, (byte3) { 14, 4, 14 }, cauldron_iron);
    block_graph_box(world, &last, 1, (byte3) { 2, 10, 2 }, (byte3) { 12, 1, 12 }, cauldron_iron);
    block_graph_box(world, &last, 1, (byte3) { 3, 10, 3 }, (byte3) { 10, 1, 10 }, cauldron_brew);   // in the rim, after it: the rim a ring
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block cauldron", first);
}

// a block: its low step over its front half (+z), its high step over its back half, their edges dark
entity spawn_block_graph_stairs(ecs* world) {
    entity last = 0;
    const entity first = block_graph_wood_palette(world, &last);
    block_graph_box(world, &last, 1, byte3_zero, (byte3) { 16, 8, 16 }, furniture_wood);
    block_graph_box(world, &last, 1, byte3_zero, (byte3) { 16, 16, 8 }, furniture_wood);
    block_graph_box(world, &last, 1, (byte3) { 0, 7, 8 }, (byte3) { 16, 1, 8 }, furniture_wood_dark);
    block_graph_box(world, &last, 1, (byte3) { 0, 15, 0 }, (byte3) { 16, 1, 8 }, furniture_wood_dark);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block stairs", first);
}

// a block: a frame round its edges, a pane of glass (furniture_glass, see through) through its middle, a cross on it
entity spawn_block_graph_window(ecs* world) {
    entity last = 0;
    const entity first = block_graph_wood_palette(world, &last);
    block_graph_swatch(world, &last, (color) { 170, 210, 235, 255 }, 0);
    block_graph_box(world, &last, 1, byte3_zero, (byte3) { 16, 2, 16 }, furniture_wood);
    block_graph_box(world, &last, 1, (byte3) { 0, 14, 0 }, (byte3) { 16, 2, 16 }, furniture_wood);
    block_graph_box(world, &last, 1, (byte3) { 0, 2, 0 }, (byte3) { 2, 12, 16 }, furniture_wood);
    block_graph_box(world, &last, 1, (byte3) { 14, 2, 0 }, (byte3) { 2, 12, 16 }, furniture_wood);
    block_graph_box(world, &last, 1, (byte3) { 2, 2, 7 }, (byte3) { 12, 12, 2 }, furniture_glass);
    block_graph_box(world, &last, 1, (byte3) { 7, 2, 6 }, (byte3) { 2, 12, 4 }, furniture_wood_dark);
    block_graph_box(world, &last, 1, (byte3) { 2, 7, 6 }, (byte3) { 12, 2, 4 }, furniture_wood_dark);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block window", first);
}

void spawn_block_graphs(ecs* world) {
    block_graph_soil = spawn_block_graph_soil(world);      // dirt
    block_graph_stone = spawn_block_graph_stone(world);    // stone, obsidian, glow stone
    block_graph_leaves = spawn_block_graph_leaves(world);
    block_graph_ore = spawn_block_graph_ore(world);
    block_graph_noisey = spawn_block_graph_noisey(world);
    block_graph_sand = spawn_block_graph_sand(world);
    block_graph_bricks = spawn_block_graph_bricks(world);
    block_graph_wood = spawn_block_graph_wood(world);
    block_graph_blended = spawn_block_graph_blended(world);  // soil_grass
    block_graph_rubble = spawn_block_graph_rubble(world);    // tall grass
    block_graph_debris = spawn_block_graph_debris(world);
    block_graph_road = spawn_block_graph_road(world);
    block_graph_flowers = spawn_block_graph_flowers(world);
    block_graph_bed = spawn_block_graph_bed(world);
    block_graph_door = spawn_block_graph_door(world);
    block_graph_lamp = spawn_block_graph_lamp(world);
    block_graph_chest = spawn_block_graph_chest(world);
    block_graph_table = spawn_block_graph_table(world);
    block_graph_table_lamp = spawn_block_graph_table_lamp(world);
    block_graph_pot_plant = spawn_block_graph_pot_plant(world);
    block_graph_bookshelf = spawn_block_graph_bookshelf(world);
    block_graph_barrel = spawn_block_graph_barrel(world);
    block_graph_crate = spawn_block_graph_crate(world);
    block_graph_anvil = spawn_block_graph_anvil(world);
    block_graph_hay_bale = spawn_block_graph_hay_bale(world);
    block_graph_woodpile = spawn_block_graph_woodpile(world);
    block_graph_flower_box = spawn_block_graph_flower_box(world);
    block_graph_lantern_post = spawn_block_graph_lantern_post(world);
    block_graph_beehive = spawn_block_graph_beehive(world);
    block_graph_cauldron = spawn_block_graph_cauldron(world);
    block_graph_stairs = spawn_block_graph_stairs(world);
    block_graph_window = spawn_block_graph_window(world);
}

// vox made by its kind's graph (its process adds Generating, its end node removes it)
void set_block_vox_graph(ecs* world, entity vox, entity graph) {
    if (graph) {
        zox_setv(vox, GenerateModel, zox_generate_model_end);
        model_graph_run(world, graph, vox);
    }
}
