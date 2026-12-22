zox_tag(Name);
zox_tag(GenerateName);      // its name to make from its seed: a town makes its homes apart (GenerateTown)

void zox_components_names(ecs* world) {
    zoxd_tag(Name);
    zoxd_tag_event(GenerateName);
}
