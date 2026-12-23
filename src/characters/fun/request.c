// the character a command is for: of the player its reply goes to (a terminal's), else the first player's (the control pipe's)
entity request_character(ecs* world, entity request) {
    const entity reply = zox_get_link(world, request, ArgReplyLink);
    entity player = zox_valid(reply) ? zox_get_link(world, reply, PlayerLink) : 0;
    if (!zox_valid(player)) {
        player = zox_players[0];
    }
    return zox_valid(player) ? zox_get_link(world, player, CharacterLink) : 0;
}
