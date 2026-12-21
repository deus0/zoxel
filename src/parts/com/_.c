zox_tag(MenuBody);
zox_tag(BodyFrame);
zox_tag(Body);
zox_tag(BodyPart);
zox_tag(GenerateBodies);  // a realm's body parts to make: its work
zox_tag(BodyModel);
zox_tag(BodyUnique);
zox_tag(BodySlot);
zox_tag(PartSlot);     // an item-owned child slot template, instantiated when its part attaches
zox_tag(PartDefinitionLink); // a slot definition's expected part item
zoxc_byte(PartSide);
#define part_side_any 0
#define part_side_left 1
#define part_side_right 2
zox_tag(ArmPart);
zox_tag(Head);
zox_tag(Hand);
zox_tag(Hips);
zox_tag(Shoulder);
zox_tag(Thigh);
zoxc_byte(BodyDirty);
zox_tag(PartsWindowLink);    // a player's currently open Parts window
zox_tag(PartsDirty);         // the body's slot structure changed; its open Parts pages reconcile
zoxc_byte3(BodySize);
zoxc_byte3(PartPosition);
zoxc_byte3(PartSize);
zoxc_byte(PartIndex);  // its CombineList entry + 1 on the body's vox (0 none), for its bone (CombineBones)
zoxc_int3(PartOffset); // for now
zoxc_float(ArmLength);  // a body's arm, shoulder to grip, metres (its wearer's, XR): its arms built to it (sys/combine.c)
zoxc_float2(BodyBuild);     // a body's muscle (x) and fat (y), 0 to 1: its parts' models (fun/build.c); its character's, saved
zoxc_float4(BodyBuildRange);    // a character kind's builds: muscle from x to y, fat from z to w (the game's data)

#define zox_generate_body_start 1
#define zox_generate_body_combine 1
#define zox_generate_body_bones 2
#define zox_generate_body_end 0

void zox_components_bodys(ecs* world) {
    zoxd_tag(MenuBody);
    zoxd_tag(BodyFrame);
    zoxd_tag(Body);
    zoxd_tag(BodyPart);
    zoxd_tag_event(GenerateBodies);
    zoxd_tag(BodyModel);
    zoxd_tag(BodyUnique);
    zoxd_tag(BodySlot);
    zoxd_tag(PartSlot);
    zoxd_nf_link(PartDefinitionLink);
    zoxd_byte(PartSide);
    zoxd_tag(ArmPart);
    zoxd_tag(Head);
    zoxd_tag(Hand);
    zoxd_tag(Hips);
    zoxd_tag(Shoulder);
    zoxd_tag(Thigh);
    zoxd_byte(BodyDirty);
    zoxd_nf_link(PartsWindowLink);
    zoxd_tag_event(PartsDirty);
    zoxd_byte3(BodySize);
    zoxd_byte3(PartPosition);
    zoxd_byte3(PartSize);
    zoxd_byte(PartIndex);
    zoxd_int3(PartOffset);
    zoxd_float(ArmLength);
    zoxd_float2(BodyBuild);
    zoxd_float4(BodyBuildRange);
    zox_add(zox_id(BodyBuild), Saved);  // its looks, as its seed (a body's parts regenerate, its build kept)
}
