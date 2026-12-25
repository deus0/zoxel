// game tests of vodes: they play the game (the player, controllers/tst)
#include "beds.c"
#include "chests.c"
#include "chest_view.c"
#include "signs.c"
#include "home_door.c"
#include "town_light.c"
#include "block_crack_light.c"
#include "block_break_player.c"

void zox_tsts_zoxel_vodes(ecs* world) {
    // beds
    zox_tst_add("bed_respawn", zox_tst_bed_respawn_ready, zox_tst_bed_respawn_check, 120);
    zox_tst_set_setup("bed_respawn", zox_tst_level_setup, 0);
    zox_tst_add("bed_wake_pad", zox_tst_bed_wake_pad_ready, zox_tst_bed_wake_pad_check, 120);
    zox_tst_set_setup("bed_wake_pad", zox_tst_level_setup, 0);
    zox_tst_set_app("bed_respawn");
    zox_tst_set_app("bed_wake_pad");
    zox_tst_add("bed_sleep", zox_tst_bed_sleep_ready, zox_tst_bed_sleep_check, 120);
    // game flow, failing (doc/todo/bugs.md, Game tests to reduce): a game test till its check has a minimal test
    zox_tst_set_game("bed_sleep");
    // chests
    zox_tst_add("chest_open", zox_tst_chest_open_ready, zox_tst_chest_open_check, 120);
    zox_tst_set_setup("chest_open", zox_tst_chest_open_setup, 0);
    zox_tst_set_app("chest_open");
    zox_tst_add("chest_view", zox_tst_chest_view_ready, zox_tst_chest_view_check, 120);
    zox_tst_set_setup("chest_view", zox_tst_chest_open_setup, 0);
    zox_tst_set_tool("chest_view");     // bsh/tools/view_chest.sh
    // signs
    zox_tst_add("sign_use", zox_tst_sign_use_ready, zox_tst_sign_use_check, 120);
    zox_tst_set_setup("sign_use", zox_tst_chest_open_setup, 0);
    zox_tst_set_app("sign_use");
    // doors
    zox_tst_add("home_door_glow", zox_tst_home_door_glow_ready, zox_tst_home_door_glow_check, 150);
    zox_tst_set_app("home_door_glow");
    zox_tst_set_game("home_door_glow");     // the whole game (tst dark_last_step is its minimal case)
    zox_tst_add("town_light", zox_tst_town_light_ready, zox_tst_town_light_check, 240);
    zox_tst_set_game("town_light");
    // vodes3
    zox_tst_add("block_crack_light", zox_tst_block_crack_light_ready, zox_tst_block_crack_light_check, 60);
    // game flow, failing (doc/todo/bugs.md, Game tests to reduce): a game test till its check has a minimal test
    zox_tst_set_game("block_crack_light");
    zox_tst_set_setup("block_crack_light", zox_tst_level_setup, 0);
    zox_tst_add("block_break_player", play_break_ready, play_break_check, 240);
    // game flow, failing (doc/todo/bugs.md, Game tests to reduce): a game test till its check has a minimal test
    zox_tst_set_game("block_break_player");
    zox_tst_set_setup("block_break_player", play_break_setup, 0);
}
