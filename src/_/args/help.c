// Launch help runs with the core modules loaded and writes to stdout in release builds.
void print_help_menu(const char* arg0) {
    printf(
        "\n"
        "Zoxel\n"
        "\n"
        "  Usage: %s [options]\n"
        "\n"
        "  Window\n"
        "    -w  --windowed          windowed mode\n"
        "    -f  --fullscreen        fullscreen, overrides the saved setting\n"
        "    -g  --halfscreen        half screen window\n"
        "    -s  --splitscreen       split screen local coop\n"
        "        --nodecor           no window decorations\n"
        "        --background        hidden window, no sound (used by tests)\n"
        "        --1080p             a 1920x1080 window (tests: screenshots at the game's size)\n"
        "        --nohud             no ui (--noui), for screenshots of the world\n"
        "        --noskybox          no skybox (tests: a plain camera background)\n"
        "        --noemitters        glow stones and lamps don't light (measuring their light's cost)\n"
        "    -z  --headless          no window\n"
        "        --vsync             vsync on (--enablevsync)\n"
        "        --novsync           vsync off (--disablevsync)\n"
        "    -tu --tinyui            ui scale 1\n"
        "    -su --smallui           ui scale 2\n"
        "\n"
        "  Graphics\n"
        "        --gles              opengl es, skips the desktop gl check\n"
        "        --es                opengl es (--opengles)\n"
        "        --openglcore        desktop opengl core\n"
        "        --verbose           verbose logs, i.e. the gl version and renderer\n"
        "\n"
        "  Game\n"
        "        --autostart         skip the menus, start a new game\n"
        "        --tiny              terrain stream distance 3, height 3\n"
        "        --medium            terrain stream distance 6, height 3\n"
        "        --large             terrain stream distance 12, height 4\n"
        "        --fog <n>           the Fog setting, 0 to 1 (i.e. 0.03 to see far)\n"
        "        --vertical <n>      terrain stream height n, the land scaled with it\n"
        "        --freeroam          free camera, not attached to the character\n"
        "        --nonpcs            no npcs (--nonpc)\n"
        "        --nohumans          no humanoid npcs (villagers)\n"
        "        --nominivoxes       no block voxes (--noblockvoxes)\n"
        "        --nosaves           saves go to a temp folder, real saves untouched\n"
        "\n"
        "  Audio\n"
        "        --nosounds          no sound effects (--nosound)\n"
        "        --nomusic           no music\n"
        "\n"
        "  Engine\n"
        "        --fps <n>           target frame rate\n"
        "        --singlethread      run systems on one thread\n"
        "    -p  --profiler          flecs profiler\n"
        "\n"
        "  Networking\n"
        "    -x  --server            server mode\n"
        "        --client            client mode\n"
        "        --online            networking on\n"
        "        --offline           networking off\n"
        "        --lan               connect to the local ip\n"
        "\n"
        "  Tests and Debugging (usually through bash bsh/tst.sh)\n"
        "        --tst <name>        run a test, exit code 0 on pass\n"
        "        --tst list          list the tests\n"
        "        --tst-errors <n>    fail a test after n logged errors (default 100)\n"
        "        --tst-timescale <f> scale test timeouts\n"
        "        --blackplague       damage every npc every 5s (stress test)\n"
        "\n"
        "    -h  --help              print this help\n"
        "\n"
        "  More in doc/commands.md\n"
        "\n",
        arg0);
    fflush(stdout);
}

static entity spawn_help_arg(ecs* world, entity manager) {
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
                if (!zox_has(command, Arg)) {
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

static void run_launch_help(ecs* world, const char* executable) {
    const entity manager = zox_new();
    invoke_arg(world, spawn_help_arg(world, manager), 0, executable);
}
