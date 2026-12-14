// a generator's work: its own tag (GenerateTilemap, its system's filter) and core Generating (busy: what waits on any
//  generator looks at that, it knows no module's tags); generate_end when its system is done
void generate_begin(ecs* world, entity e, entity tag) {
    zox_add_id(e, tag);
    zox_add(e, Generating);
}

void generate_end(ecs* world, entity e, entity tag) {
    zox_remove_id(e, tag);
    zox_remove(e, Generating);
}
