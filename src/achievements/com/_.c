// zoxc_userdata(Achievement);
zox_tag(Achievement);
zox_tag(GenerateAchievements);  // a realm's achievements to make: its work

void zox_components_achievements(ecs* world) {
    // zoxd_userdata(Achievement);
    zoxd_tag(Achievement);
    zoxd_tag_event(GenerateAchievements);
}
