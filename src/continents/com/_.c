zox_tag(Continent);
zox_tag(ContinentLink);                 // a region -> the continent it's in
zoxc_int2(ContinentPosition);
zoxc_hashmap(ContinentLinks, int2)      // a terrain's, by their positions

void zox_components_continents(ecs* world) {
    zoxd_tag(Continent);
    zoxd_nf_link(ContinentLink);
    zoxd_int2(ContinentPosition);
    zoxd_hashmap(ContinentLinks);
}
