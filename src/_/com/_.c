// NOTE: Core components for entire engine!
// General
zox_tag(ZoxSystem);
zox_tag(Disabled);
zox_tag(Invisible);         // generic visibility: not drawn (the draws filter !Invisible), shown without it
zox_tag(Dead);
zox_tag(PreDeath);
zox_tag(DeathDirty);
zox_tag(BuildDisabled);
zox_tag(DebugEntity);
zox_tag(PreInitialize);
zox_tag(Initialize);
zox_tag(Booted);
zox_tag(Run);
zox_tag(Generating);        // busy, made over frames (non fragmenting, no system filters on it): a Model while its blueprint
                            //  runs, a texture while its generator's tag (GenerateTilemap) waits, generate_begin
zox_tag(Loading);    // loading, under a load screen (a terrain till its near chunks are in, a save's files): what's
                    //  between isn't seen
zox_tag(Dirty);     // an event: something changed (non fragmenting, observers react, dirty_cleanup_event removes it)
zox_tag(Refresh);   // for systems: becomes Update the frame after (fragmenting), i.e. texts, grids
zox_tag(Update);
zox_tag(TriggerBegin);
zox_tag(Begin);
zox_tag(TriggerEnd);
zox_tag(End);
zox_tag(TriggerExit);
zox_tag(Exit);
zoxc_float(Rate);           // how often a second, generic (i.e. a dot's Damage a second times this)
zox_tag(SystemLink);
zox_tag(DestroyInFrame);
zoxc_float(RadiusFloat);
zoxc_float(HeightFloat);
// Basic node states
// zoxc_byte(Active);
zoxc_byte(SpawnChance);
zoxc_byte(Count);           // how many, generic (i.e. a sprinkle node's dots)
zoxc_byte(Busy);
zoxc_byte(Ready);
zox_tag(Generate);          // to be made: the system of its kind (Biome, NodeGraphLinker) makes it and removes this, added
                            //  again before then it is made once, as it is by then; Generating while it takes frames
zoxc_byte(GenerateCounter);  // modules' work left on an entity while it's Generating (fun/generate.c)
zoxc_byte(SimulationLod);    // how closely a thing is simulated: 0 in full, each step up half the detail (a tunk its maps)
zoxc_double(DiedTime);
// identitys
zoxc_ulong(ID); // Persistent entity identity; zero is unassigned.
zoxc_entity2(ParentChanged);
zoxc_lint(Seed);
zox_tag(FixedString);
zoxc_fixed_string(ZoxName, 64);
// generic values: data any module can hold, i.e. a nodegraph's variables (nodes/fun/variables.c)
zoxc_byte(ByteValue);
zoxc_byte3(Byte3Value);
zoxc_int(IntValue);
zoxc_int3(Int3Value);
zoxc_float(FloatValue);
zoxc_float3(Float3Value);
zoxc_color(ColorValue);
zox_tag(ValueLink);          // an entity value, a reference (a shape, a model), not owned
// rarity: how seldom a thing is found, most often first (an ore's, gam/zoxel/blocks/ins/ore.c); rarity_level, rarity_tag
zox_tag(Common);
zox_tag(Uncommon);
zox_tag(Rare);
zox_tag(Epic);
zox_tag(Legendary);
// time events
// used for editor
zoxc_byte(EntityDirty);
zoxc_entity(Target);         // the entity it targets: a camera its character, a pointer its ui, an npc who it sees
zox_tag(TerrainLink);        // a realm, character, camera or map's terrain
zoxc_entity(ComponentTarget);
zoxc_byte(ComponentType);
// Measurements
zoxc_byte(Radius);
zoxc_byte(Height);
zoxc_float2(Size2);
zoxc_float3(Size3);
zoxc_int2(PixelSize);
// Arrays
#define zox_load_none 0
#define zox_load_begin 1
#define zox_load_done 2
// Trigers
zoxc_state(TriggerActionA);
zoxc_state(TriggerActionB);
zoxc_state(TriggerActionE);

// a thing's rarity, 0 (Common or none) to 4 (Legendary)
static inline byte rarity_level(ecs* world, entity e) {
    return zox_has(e, Legendary) ? 4 : zox_has(e, Epic) ? 3 : zox_has(e, Rare) ? 2 : zox_has(e, Uncommon) ? 1 : 0;
}

// a rarity level's tag (0 to 4, past 4 Legendary's)
static inline entity rarity_tag(byte level) {
    const entity tags[5] = { zox_id(Common), zox_id(Uncommon), zox_id(Rare), zox_id(Epic), zox_id(Legendary) };
    return tags[level < 4 ? level : 4];
}

void zox_components_core(ecs* world) {
    // General - zoxd_nf_tag
    zoxd_tag(ZoxSystem);
    zoxd_tag_event(Disabled);
    zoxd_tag(Invisible);
    zoxd_tag_event(Dead);
    zoxd_tag_event(PreDeath);
    zoxd_tag_event(DeathDirty);
    zoxd_tag_event(BuildDisabled);
    zoxd_tag(DebugEntity);
    zoxd_tag(Common);
    zoxd_tag(Uncommon);
    zoxd_tag(Rare);
    zoxd_tag(Epic);
    zoxd_tag(Legendary);
    zoxd_tag_event(Initialize);
    zoxd_nf_tag(Booted);
    zoxd_tag_event(Run);
    zoxd_nf_tag(Generating);
    zoxd_tag(Loading);
    zoxd_tag_event(PreInitialize);
    zoxd_nf_tag(Dirty);
    zoxd_tag_event(Refresh);
    zoxd_tag_event(Update);
    // Basic node states
    zoxd_tag_event(TriggerBegin);
    zoxd_tag_event(Begin);
    zoxd_tag_event(TriggerEnd);
    zoxd_tag_event(End);
    zoxd_tag_event(TriggerExit);
    zoxd_tag_event(Exit);
    // Events
    // Data
    zoxd_byte(SpawnChance);
    zoxd_byte(Count);
    zoxd_float(Rate);
    zoxd_byte(Busy);
    zoxd_byte(Ready);
    zoxd_tag_event(Generate);
    zoxd_byte(GenerateCounter);
    zoxd_byte(SimulationLod);
    zoxd_nf_link(SystemLink);
    zoxd_double(DiedTime);
    // ids
    zoxd_ulong(ID);
    zoxd_entity2(ParentChanged);
    zoxd_not_inherited(ID);
    zoxd_lint(Seed);
    zoxd_tag(FixedString);
    zoxd_fixed_string(ZoxName);
    zoxd_byte(ByteValue);
    zoxd_byte3(Byte3Value);
    zoxd_int(IntValue);
    zoxd_int3(Int3Value);
    zoxd_float(FloatValue);
    zoxd_float3(Float3Value);
    zoxd_color(ColorValue);
    zoxd_nf_link(ValueLink);
    // timed
    zoxd_tag(DestroyInFrame);
    // editor
    zoxd_byte(EntityDirty);
    zoxd_entity(Target);
    zoxd_nf_link(TerrainLink);
    zoxd_entity(ComponentTarget);
    zoxd_byte(ComponentType);
    // Measurements
    zoxd_byte(Radius);
    zoxd_byte(Height);
    zoxd_float(RadiusFloat);
    zoxd_float(HeightFloat);
    zoxd_float2(Size2);
    zoxd_float3(Size3);
    zoxd_int2(PixelSize);
    // Arrays
    // Triggers
    zoxd_state(TriggerActionA);
    zoxd_state(TriggerActionB);
    zoxd_state(TriggerActionE);
}
