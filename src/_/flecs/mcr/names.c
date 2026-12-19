#include "entity_interface.c"
// #define zox_debug_spawning

// an entity's components as text, for logs saying what an unexpected entity is; the caller frees it
#define zox_type_string(e)\
    ecs_type_str(world, ecs_get_type(world, e))

#define zox_sys_name() \
    ecs_get_name(it->world, it->system)

#define zox_set_name(e, name)\
    ecs_set_name(world, e, name)

#define zox_get_name_type(type)\
    zox_get_name(ecs_id(type))

// -- ? --
void zox_set_entity_name(
    ecs *world,
    entity e,
    const char* name)
{
    if (!e || !name) {
        return;
    }
    char buffer[128]; // ample stack buffer, tune size
    int nlen = snprintf(buffer, sizeof(buffer), "%s_%lu", name, (unsigned long)e);
    if (nlen < 0 || nlen >= (int)sizeof(buffer)) {
        zox_loge("Entity name too long");
        return;
    }
    ecs_set_name(world, e, buffer);
}

void zox_set_name_spawned(ecs *world, entity e, const char* name) {
#ifdef zox_names
    zox_set_entity_name(world, e, name);
#endif
}

// a key as a name: a char that would break a path becomes _, cut at size - 1, 0 if it was cut
static inline byte zox_persistent_key(const char* key, char* out, size_t size) {
    size_t i = 0;
    for (; key[i] && i < size - 1; i++) {
        const char c = key[i];
        const byte keep = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
        out[i] = keep ? c : '_';
    }
    out[i] = 0;
    return !key[i];
}

// a name that stays the same each session, without the entity id (a saved prefab's path, i.e. realm_42.Health)
//  - always set (not only with zox_names), a char that would break a path (not a letter, digit or _) becomes _
//  - unique among its parent's children: a second Sword is Sword_2 (set its parent first; made in the same order
//    each session, i.e. from a seed, so it keeps its suffix)
//  - a key past 55 chars is cut there, and says so (a path's segment, saves keep them short)
void zox_set_persistent_name(ecs* world, entity e, const char* key) {
    if (!e || !key || !key[0]) {
        return;
    }
    char base[56];
    if (!zox_persistent_key(key, base, sizeof(base))) {
        zox_logw("the persistent name [%s] is cut to [%s]", key, base);
    }
    const EcsParent* non_fragment = ecs_get(world, e, EcsParent);     // a slot's parent doesn't fragment
    const entity parent = non_fragment ? non_fragment->value : ecs_get_parent(world, e);
    char name[64];
    snprintf(name, sizeof(name), "%s", base);
    for (int n = 2; ; n++) {
        const entity other = ecs_lookup_child(world, parent, name);
        if (!other || other == e) {
            break;
        }
        snprintf(name, sizeof(name), "%s_%i", base, n);
    }
    ecs_set_name(world, e, name);
}

#define zox_set_unique_name(e, name)\
    zox_set_name_spawned(world, e, name)

#define zox_set_name_e(e, name)\
    zox_set_entity_name(world, e, name);
