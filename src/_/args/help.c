// Launch help: each module adds its lines (zox_launch_help in its import), printed under their section; core's last
typedef struct {
    const char* section;
    const char* lines;
} zox_launch_help_lines;
#define zox_launch_helps_max 64
zox_launch_help_lines zox_launch_helps[zox_launch_helps_max];
int zox_launch_helps_count = 0;

void zox_launch_help(const char* section, const char* lines) {
    if (zox_launch_helps_count < zox_launch_helps_max) {
        zox_launch_helps[zox_launch_helps_count++] = (zox_launch_help_lines) { section, lines };
    }
}

void print_help_menu(const char* arg0) {
    printf("\nZoxel\n\n  Usage: %s [options]\n", arg0);
    // each section once, in the order modules added them, its lines from every module
    for (int i = 0; i < zox_launch_helps_count; i++) {
        byte printed = 0;
        for (int j = 0; j < i; j++) {
            printed |= !strcmp(zox_launch_helps[j].section, zox_launch_helps[i].section);
        }
        if (printed) {
            continue;
        }
        printf("\n  %s\n", zox_launch_helps[i].section);
        for (int j = i; j < zox_launch_helps_count; j++) {
            if (!strcmp(zox_launch_helps[j].section, zox_launch_helps[i].section)) {
                printf("%s", zox_launch_helps[j].lines);
            }
        }
    }
    printf(
        "\n"
        "  Engine\n"
        "        --fps <n>           target frame rate\n"
        "        --singlethread      run systems on one thread\n"
        "    -p  --profiler          flecs profiler\n"
        "        --verbose           verbose logs, i.e. the gl version and renderer\n"
        "\n"
        "  Tests (usually through bash bsh/tst.sh)\n"
        "        --tst <name>        run a test, exit code 0 on pass\n"
        "        --tst list          list the tests\n"
        "        --tst-errors <n>    fail a test after n logged errors (default 100)\n"
        "        --tst-timescale <f> scale test timeouts\n"
        "        --tst-record <path> record the test to a gif\n"
        "\n"
        "    -h  --help              print this help\n"
        "\n"
        "  More in doc/commands.md\n"
        "\n");
    fflush(stdout);
}

entity spawn_help_arg(ecs* world, entity manager) {
    const entity arg = spawn_arg(world, manager, "help");
    zox_add(arg, ArgHelp);
    set_ArgUsage(world, arg, "/help");
    return arg;
}

static void arg_help_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity request = it->entities[i];
        const entity arg = zox_get_link(world, request, ArgLink);
        if (!arg || !zox_has(arg, ArgHelp)) {
            continue;
        }
        if (!zox_get_link(world, request, ArgReplyLink)) {
            print_help_menu(zox_get(request, ArgText)->value);
            continue;
        }
        char help[sizeof(((ArgResult*) 0)->value)] = "";
        size_t used = 0;
        iter children = zox_children(world, zox_get_parent(world, arg));
        while (zox_children_next(children)) {
            for (int j = 0; j < children.count; j++) {
                const entity command = children.entities[j];
                if (!zox_has(command, Arg) || zox_has(command, ArgHidden)) {
                    continue;
                }
                const ArgUsage* usage = zox_get(command, ArgUsage);
                const ZoxName* name = zox_get(command, ZoxName);
                if (!usage && !name) {
                    continue;
                }
                const int length = snprintf(help + used, sizeof(help) - used, "%s%s%s",
                    used ? "\n" : "", usage ? "" : "/", usage ? usage->value : name->value);
                if (length < 0 || (size_t) length >= sizeof(help) - used) {
                    help[used] = 0;
                    zox_children_end(children);
                    finish_arg(world, request, help);
                    return;
                }
                used += length;
            }
        }
        finish_arg(world, request, help);
    }
}

void run_launch_help(ecs* world, const char* executable) {
    const entity manager = zox_new();
    zox_delete(invoke_arg(world, spawn_help_arg(world, manager), 0, executable));
}
