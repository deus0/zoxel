// A player's held-item icon can be on their own canvas or the shared pause canvas.
entity get_player_data_mouse(ecs* world, entity player) {
    if (!zox_valid(player)) {
        return 0;
    }
    entity found = 0;
    zox_each_link(world, player, CanvasLink, canvas) {
        const entity mouse = zox_get_child_by_id(world, canvas, zox_id(DataMouse));
        if (zox_valid(mouse)) {
            found = mouse;
            break;
        }
    }
    return found;
}

#include "transfer.c"
