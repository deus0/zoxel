#include "saving.c"
#include "children.c"
#include "debug_types.c"
#include "realm.c"
#include "light.c"

// Placed lasts until the merge its observers run at
void character_placed_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_remove(it->entities[i], Placed);
    }
}

void zox_systems_characters3(ecs *world) {
    zox_on_add(character_placed_event, [none] characters3.Placed);
    // Spawns render children
    zox_system_1(
        character_children_spawn_system,
        zoxp_spawn,
        [in] characters.GenerateCharacter,
        [in] rendering.RenderDepth,
        [none] Character3,
    );
    zox_system(
        character_light_system,
        zoxp_update,
        [in] transforms3.Position3D,
        [out] rendering.Brightness,
        [out] rendering.BlockBrightness,
        [in] ?colliders.ColliderHole,
        [none] Character3
    );
    zox_system_1(
        character_save_system,
        zoxp_spawn,
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [out] characters3.SavedPlace,
        [none] saves.SaveJournal
    );
}

/*zox_system(
    character3_type_debug_system,
    zoxp_update,
    [in] lines3.DebugCubeLines,
    [in] characters3.Character3Type,
    [out] colorz.Color,
    [none] Character3
);*/
