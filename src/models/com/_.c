#include "../wfc/com/_.c"

zox_tag(Model);
zox_tag(PinCutout);
zox_tag(VoxFile);
zox_tag(ModelGroup);
zox_tag(HueComplement);    // a colors node: its colour the complement of the model's first (seeded hue, contrast); a
                           //  tint node: the vox's Color's (sys/block.c block_node_tint)
zox_tag(ModelCharacter);
zox_tag(BakeModel);
zox_tag(UpdateRendererLod);      // an owner at a new RenderDepth: its renderer child's lod mesh to link (sys/renderer_lod.c)
// a model node's kind (set_model_node_kind): its process's events and systems filter on it
zox_tag(ModelColorsNode);
zox_tag(ModelFillNode);         // an ellipsoid in each box of its "shape" input
zox_tag(ModelPaintNode);
zox_tag(ModelSizeNode);
zox_tag(ModelBoxNode);          // a fill as a box from a corner, voxel 0 cuts air (a shirt's neck)
zox_tag(ModelSprinkleNode);     // Count seeded dots of its voxel in the air on a surface (crumbs, sprinkles)
zox_tag(ModelSpeckleNode);      // Count seeded spots painted on a surface (chocolate chips, freckles)
zox_tag(ModelStripesNode);      // Count upright stripes of its voxel down the front of its box, over its surface (a shirt's)
zox_tag(ModelScatterNode);      // its PinA "voxel" by its PinB "chance" (a percent) in each voxel, seeded (sys/scatter.c)
zox_tag(ModelEndNode);
zox_tag(ModelMutateNode);       // the model's colours mutated by its seed (eve/mutate.c)
zox_tag(ModelTracesNode);       // Count circuit traces of its voxel over the model's surface (eve/traces.c)
zox_tag(ModelLedsNode);         // lights chasing along the box's 12 edges, a step a frame (eve/leds.c)
zox_tag(ModelRuneNode);         // a seeded rune on its core through each face's middle, on active frames (eve/rune.c)
zox_tag(ModelHollowNode);       // a box in MaskOctree, its visible inside cut away leaving NodeThickness
zox_tag(ModelFillShapeNode);    // fill boxes from its "shape" input, a Shape3Union or scaled shape output
zox_tag(ModelShapeNode);        // makes a box shape (its "position" and "size" inputs) for its "shape" output (eve/shape.c)
// a block's (sys/block.c, doc/plans/block_vox_nodes.md): its vox's settings, its palette's layout
zox_tag(ModelShadesNode);       // the palette: VoxUniqueColors shades of Color (VoxColorRange), the fracture dark
zox_tag(ModelVoronoiNode);      // VRegions seeded regions, their borders the dark (voronoi3)
zox_tag(ModelNoiseNode);        // a random shade per voxel, not the dark (vnoise3)
zox_tag(ModelOutlineNode);      // the cube's 12 edges black (vox_outlines)
zox_tag(ModelRampNode);         // the palette: Count brightening steps of Color (sand)
zox_tag(ModelErodeNode);        // air eaten 1 to 5 deep into every side but the bottom (vnoise3_spray_side)
zox_tag(ModelDarkNode);         // the palette's dark the vox's SecondaryColor (bricks' mortar)
zox_tag(ModelCellsNode);        // a grid of cells (CellGrid), gaps and chipped edges the dark, rows staggered (bricks)
zox_tag(ModelMotifNode);        // a bold pattern over the cube, its palette its own (NodeMotif, gen/motifs.c: cobbles, columns, scales..)
zox_tag(ModelRingsNode);        // rings about the y axis in the shades' lower half, brighter and darker by turns (wood)
zox_tag(ModelBandNode);         // a shell on the 4 sides in the shades' upper half, darkened, streaked (wood's bark)
zox_tag(ModelFieldNode);        // waves through the cube, a voxel's height on the palette (sand)
zox_tag(ModelLayerNode);        // a band of random shades over the top (a grass top)
zox_tag(ModelBorderNode);       // the latest shades' voxels next to another layer above or below: their dark (a seam)
zox_tag(ModelTuftsNode);        // RubbleCount seeded stalks up to RubbleHeight (grass: build_vox_tufts)
zox_tag(ModelFallNode);         // its voxels fall: dropped, then slid off heaps' edges till they settle (debris)
zox_tag(ModelRubbleNode);       // piles of small stones on the floor, chips around them (rubble, debris)
zox_tag(ModelGrowthRingsNode);  // rings about the y axis, light wood and a dark line by turns, wavering (wood's ends)
zox_tag(ModelBarkNode);         // bark shades added, a shell on the 4 sides of plates and vertical grooves (wood)
zox_tag(ModelStrataNode);       // bands across the cube a shade lighter or darker (rock, earth)
zox_tag(ModelPebblesNode);      // Count stones (its vox's VoxPebbles over it), a greyed lighter colour added, darker rims (ShadeSecondary: of SecondaryColor)
zox_tag(ModelRootsNode);        // Count thin dark roots down from the top (dirt under grass)
zox_tag(ModelSunNode);          // lit from above: the top lighter, the bottom darker, under air lighter
zox_tag(ModelGrainNode);        // each voxel a shade up or down at random (fine grain)
zox_tag(ModelVeinsNode);        // veins of the latest shades wandering over the faces (Count, else 6), more, longer, glinting for a rarer
                                //  vox (rarity_level: an ore's)
zox_tag(ShadeSorted);           // a shades node: its shades darkest first, all of them in its range
zox_tag(ShadeSecondary);        // a shades node: of the vox's SecondaryColor (a grass block's soil)
// furniture's (a bed, a door, a lamp, a chest): a palette colour a node, a box a node
zox_tag(ModelTintNode);         // a colour: the vox's Color times its Brightness (HueComplement: the wood's complement)
zox_tag(ModelSwatchNode);       // a colour: its input (PinColor), a graph variable its model sets its own of
zox_tag(ModelBlockBoxNode);     // a box of NodeVoxel, Shape3Position and Shape3Size in u (a 16th of a block)
zox_tag(ModelSurfaceNode);      // the voxels seen of a colour (NodeVoxel) drawn as a material (NodeSurface), in shades of it
zoxc_byte(NodeSurface);         // a surface node's material (surface_type)
zoxc_byte(NodeBlocks);          // a block box node's cube: its blocks a side (1 if none: a bed's 2, a lamp's 4)
zoxc_byte(NodeBulge);           // a block box node drawn round, up its box (a barrel): its ends this many u narrower all round, 0 straight
zoxc_byte(NodeGlow);            // a tint, swatch or shades node: its colours' glow (ColorGlows)
zox_tag(EndCubeSize);           // an end node: its vox's ChunkSize the whole cube, not its voxels' bounds (furniture
                                //  sits in its cube's low corner, its mesh placed by the cube)
zox_tag(ModelHueNode);          // the shades' upper half a hue of its own, each shade near it (flowers' petals)
zox_tag(ModelStemsNode);        // stems up from the bottom in the shades' lower half, tops in the upper (flowers)
typedef struct {
    entity pin;                 // a create shape node's output
    byte3 position, size;
} ModelRunShape;
zoxc_arrayd(ModelRunShapes, ModelRunShape);    // a model's run's create shape nodes' boxes (made and read in its run:
                                                //  not entities), with its ModelRun
typedef struct {
    entity graph;
    lint seed;                  // its random state, 0 till a node seeds it from its model's
    byte step;                  // its next step: it goes on from it after a wfc (GenerateWfc) or past a frame's budget
    byte waiting;               // its step before a wfc, its snapshot (a preview's) taken once it's done
    byte palette;               // its palette nodes set: range, dark (model_run_has_range, model_run_has_dark: sys/block.c)
    byte2 range;
    byte dark;
    byte sized;                 // its size set (a size node's box, its "size" variable's), nodes after scale to it
    byte3 size;
} ModelRun;                 // a model's graph run by its stack (sys/stack.c), on the model till it's done; its own
                            //  values its model's variables (model_run_set)
zoxc_custom(ModelRun);
typedef struct {
    uint attempts, fallbacks, failures;
    uint hierarchy_solved, hierarchy_skipped;
    size_t peak_wave_bytes;
    double wfc_ms;
    uint feature_sites, feature_matches, feature_on_site, solid, largest_piece;
    uint structure_overlap, structure_union;
    uint64_t occupancy_hash;
    const char* stage_folder;   // borrowed from the CLI request for the lifetime of its run
    byte stage_export_failed;
} ModelRunReport;
zoxc_custom(ModelRunReport);
zox_tag(ModelGraph);        // a model graph (spawn_model_graph): it can be previewed (eve/snapshot.c)
zox_tag(SameXZ);
zox_tag(SameXY);
zoxc_float6(ModelRatio);
zoxc_byte(EyeRidge);
zoxc_byte3(EyeSize);
zoxc_byte3(CellGrid);         // a cells node's cells across the block on each axis (bricks 4, 8, 4)
// a motif node's patterns
typedef enum {
    motif_cobbles,      // rounded stones fitted together
    motif_columns,      // tall posts, broken here and there
    motif_slabs,        // staggered courses
    motif_flakes,       // thin flat plates
    motif_crystals,     // big facets, a light and a dark side each
    motif_ripples,      // wavy layers
    motif_swirls,       // contours, as marble's
    motif_zigzags,      // chevrons
    motif_scales,       // rows of round scales, each over the row under it
    motif_spots,        // round spots with a rim, on a plain ground
    motif_web,          // threads round big cells
    motif_weave,        // strips over and under
    motif_mosaic,       // square tiles, big and small
    // set in a stone's plates
    motif_gems,         // cut diamonds
    motif_cubes,        // square crystals
    motif_seams,        // a slanted seam of shards
    motif_drifts,       // soft mounds, glinting here and there
    motif_fractures,    // straight cracks right through, as glass
    motif_end
} motif_type;
// a motif node's look: which pattern, and how it's drawn
typedef struct {
    byte motif;     // motif_type
    byte size;      // percent of its usual
    byte gap;       // hundredths of a u: the dark between its features
    byte dark;      // percent: the gaps' colour of the block's, sand's soft, stone's deep
    byte contrast;  // percent: how far its shades spread from the block's colour
    byte second;    // percent of its features in the vox's SecondaryColor (they glow: NodeGlow)
    byte third;     // in its TertiaryColor
    byte grain;     // percent of its voxels a shade off, its features' edges as ragged if not hard: soil's crumbs
    byte hard;      // its features' edges lit from above, stone's
} BlockMotif;
zoxc(NodeMotif, BlockMotif);
// what a surface node draws a box as (gen/surfaces.c)
typedef enum {
    surface_wood,       // planks across a wide side, a grain along them, a knot here and there
    surface_staves,     // wood, its planks upright (a barrel)
    surface_rings,      // a log's cut end: rings, a dark rim
    surface_metal,      // a lit rim, a few dents and scratches, rivets along a hoop
    surface_cloth,      // a weave, a stitched hem
    surface_straw,      // short strands
    surface_clay,       // rings from its wheel round it, a speck here and there
    surface_end
} surface_type;
zoxc_byte(PlaceType);
zoxc_byte(NodeVoxel);
zoxc_byte(NodeThickness);
zoxc_byte(NodeColors);
zoxc_float3(ColorMutation);   // a mutate node's range: hue turn (degrees), saturation added, value change (a share)
zoxc_float6(ColorHSV);        // a colors node's colour seeded in this range: hue (degrees), saturation, value (0 to 100)
// animations: a VoxAnimation (a model group) whose children are its frames (spawn_blueprint_animation)
zox_tag(VoxAnimation);        // a model group of an animation's frames, played in ModelFrame order
zoxc_byte(AnimationFps);      // a VoxAnimation's frames a second
zoxc_byte(ModelFrame);        // a frame's place in its VoxAnimation, its nodes read it (leds chase by it)
zoxc_byte(ModelFrameTarget);  // the frame a vox heads for, a frame at a time (its Rate a second: vox_crack_system)
// a crack vox (fun/crack.c): its cracks (textures' VoxCracks) shown on its own model's voxels (its CloneVoxLink's)
zox_tag(VoxCracksDirty);      // its cracks changed (a new hit): the frame shown is made again
zox_tag(VoxGaps);             // its cracks are voxels gone, no crack colour (fun/gaps.c)
zox_tag(ModelActive);         // a frame of an animation shown while its block is on (rune lights on it)
zox_tag(ActiveModelLink);     // a block's model while it's on (its chunk's ActiveOctree), its ModelLink while off
zox_tag(ModelAnimated);       // a block (and its block voxes) whose models are VoxAnimations (vodes3 animate)
// voxes
zoxc_byte(RubbleHeight);
zoxc_byte(VoxUniqueColors);
zoxc_int(RubbleCount);
zoxc_byte(VRegions);
zoxc_float(VoxColorRange);
zoxc_byte(VoxPebbles);          // its pebbles node's stones, over the node's Count (snow's 0: none in its sand's graph)

// its settings, each its own tag (a setting's observer finds it by it, not its name)
zox_tag(SettingBlockRes);
zox_tag(SettingOutlines);
zox_tag(SettingTerrainRes);

void zox_components_models(ecs* world) {
    zoxd_tag_event(UpdateRendererLod);
    zoxd_tag(VoxFile);
    zoxd_tag(SettingBlockRes);
    zoxd_tag(SettingOutlines);
    zoxd_tag(SettingTerrainRes);

    zoxd_tag(Model);
    zox_components_wfc(world);
    zoxd_tag(PinCutout);
    zoxd_tag(ModelGroup);
    zoxd_tag(HueComplement);
    zoxd_tag(ModelCharacter);
    zoxd_tag(BakeModel);
    zoxd_tag(ModelColorsNode);
    zoxd_tag(ModelFillNode);
    zoxd_tag(ModelPaintNode);
    zoxd_tag(ModelSizeNode);
    zoxd_tag(ModelBoxNode);
    zoxd_tag(ModelSprinkleNode);
    zoxd_tag(ModelSpeckleNode);
    zoxd_tag(ModelStripesNode);
    zoxd_tag(ModelScatterNode);
    zoxd_tag(ModelEndNode);
    zoxd_tag(ModelMutateNode);
    zoxd_tag(ModelTracesNode);
    zoxd_tag(ModelLedsNode);
    zoxd_tag(ModelRuneNode);
    zoxd_tag(ModelHollowNode);
    zoxd_tag(ModelFillShapeNode);
    zoxd_tag(ModelShapeNode);
    zoxd_tag(ModelShadesNode);
    zoxd_tag(ModelVoronoiNode);
    zoxd_tag(ModelNoiseNode);
    zoxd_tag(ModelOutlineNode);
    zoxd_tag(ModelRampNode);
    zoxd_tag(ModelErodeNode);
    zoxd_tag(ModelFieldNode);
    zoxd_tag(ModelDarkNode);
    zoxd_tag(ModelCellsNode);
    zoxd_tag(ModelMotifNode);
    zoxd_tag(ModelRingsNode);
    zoxd_tag(ModelBandNode);
    zoxd_tag(ModelLayerNode);
    zoxd_tag(ModelBorderNode);
    zoxd_tag(ModelTuftsNode);
    zoxd_tag(ModelFallNode);
    zoxd_tag(ModelRubbleNode);
    zoxd_tag(ModelGrowthRingsNode);
    zoxd_tag(ModelBarkNode);
    zoxd_tag(ModelStrataNode);
    zoxd_tag(ModelPebblesNode);
    zoxd_tag(ModelRootsNode);
    zoxd_tag(ModelSunNode);
    zoxd_tag(ModelGrainNode);
    zoxd_tag(ModelVeinsNode);
    zoxd_tag(ShadeSorted);
    zoxd_tag(ShadeSecondary);
    zoxd_tag(ModelTintNode);
    zoxd_tag(ModelSwatchNode);
    zoxd_tag(ModelBlockBoxNode);
    zoxd_tag(ModelSurfaceNode);
    zoxd_byte(NodeSurface);
    zoxd_byte(NodeBlocks);
    zoxd_byte(NodeBulge);
    zoxd_byte(NodeGlow);
    zoxd_tag(EndCubeSize);
    zoxd_tag(ModelHueNode);
    zoxd_tag(ModelStemsNode);
    zoxd(ModelRun);
    zoxd_arrayd(ModelRunShapes);
    zoxd(ModelRunReport);
    zoxd_tag(ModelGraph);
    zoxd_tag(SameXZ);
    zoxd_tag(SameXY);
    zoxd_float6(ModelRatio);
    zoxd_byte(EyeRidge);
    zoxd_byte3(EyeSize);
    zoxd_byte3(CellGrid);
    zoxd(NodeMotif);
    zoxd_byte(PlaceType);
    zoxd_byte(NodeVoxel);
    zoxd_byte(NodeThickness);
    zoxd_byte(NodeColors);
    zoxd_float3(ColorMutation);
    zoxd_float6(ColorHSV);
    zoxd_tag(VoxAnimation);
    zoxd_byte(AnimationFps);
    zoxd_byte(ModelFrame);
    zoxd_byte(ModelFrameTarget);
    zoxd_tag(VoxCracksDirty);
    zoxd_tag(VoxGaps);
    zoxd_tag(ModelActive);
    zoxd_nf_link(ActiveModelLink);
    zoxd_tag(ModelAnimated);
    // TODO: Voxes
    zoxd_byte(RubbleHeight);
    zoxd_byte(VoxUniqueColors);
    zoxd_byte(VRegions);
    zoxd_int(RubbleCount);
    zoxd_float(VoxColorRange);
    zoxd_byte(VoxPebbles);
}
