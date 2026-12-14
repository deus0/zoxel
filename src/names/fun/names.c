// names are lowercase in data ("bronze coin"), found by them in any case; game text shows them each word capitalised
//  ("Bronze Coin", name_text): labels, tooltips, dialogue, the quest tracker, nameplates
const char* name_text(const char* name, char* text, uint size) {
    uint i = 0;
    for (; name && name[i] && i + 1 < size; i++) {
        text[i] = i == 0 || name[i - 1] == ' ' ? ascii_to_upper(name[i]) : name[i];
    }
    text[i] = '\0';
    return text;
}

// whether a name is the one asked for: its case ignored, an _ for a space (a command's words split on spaces)
byte name_is(const char* name, const char* asked) {
    for (; *name && *asked; name++, asked++) {
        if (tolower(*name) != (*asked == '_' ? ' ' : tolower(*asked))) {
            return 0;
        }
    }
    return !*name && !*asked;
}

// parent's first child with tag (an id) named name (its ZoxName, name_is), 0 if none: a realm's item, stat, quest
//  (a node graph's variables and pins match exactly: find_named_child, "Width" a pin's, "width" a variable's)
entity child_named(ecs* world, entity parent, entity tag, const char* name) {
    iter it = zox_children(world, parent);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_has_id(e, tag) && zox_has(e, ZoxName) && name_is(zox_getv(e, ZoxName), name)) {
                zox_children_end(it);
                return e;
            }
        }
    }
    return 0;
}
