/*
 * +-------------------------------------------------------+
 * | Zox Module: Skills                                    |
 * |                                                       |
 * |  Abilities - Effects - Cooldowns - Skill Trees        |
 * |                                                       |
 * +-------------------------------------------------------+
 */
#include "set/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "eve/_.c"
#include "ui/_.c"
#include "auras/_.c"
#include "tst/_.c"
#include "portals/_.c"      // its tests use the fixtures above

static void process_launch_skills(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "skills"), argv)) {
            process_arguments_skills(world, argv, 3);
        }
    }
}

void import_skills(ecs* world) {
    zox_module(skills);
    zox_launch_help("Debugging",
        "        --blackplague       damage every npc every 5s (stress test)\n");
    zox_components_skills(world);
    zox_systems_skills(world);
    spawn_prefabs_skills(world);
    zox_systems_blackplague(world);
    spawn_launch_arg(world, zox_lookup(world, "skills"), "--blackplague");
    zox_on_add(process_launch_skills, [none] args.ArgInvoke);
    zox_events_skills(world);
    zox_add_module(skills_ui);
    zox_add_module(auras);
    zox_add_module(portal_skills);
#ifdef zox_tests
    zox_tsts_aura_particles(world);
    zox_tsts_punch_wind_up(world);
    zox_tsts_play_dead(world);
    zox_tsts_debuff_refresh();
    zox_tsts_dots();
    zox_tst_add("burn_death", zox_tst_burn_death_ready, zox_tst_burn_death_check, 60);
    zox_tst_set_manual("burn_death");
    zox_tst_set_setup("burn_death", zox_tst_world_setup, 1);
    zox_tst_add("damage_resolution", zox_tst_damage_resolution_ready, NULL, 10);
    zox_tst_set_setup("damage_resolution", NULL, 1);
#endif
}
