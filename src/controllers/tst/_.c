#include "character_saves.c"
#include "journal_frame.c"
#include "void_player.c"
// tst: player_spawn, a new realm spawns the player's character standing in the terrain
//  - waits for the player's character to be grounded, outside solid blocks and above ground
//  - the character's block is air (not stuck in the ground) and it hasn't fallen out of the world
//  - it stands on ground: a solid block a few blocks under it
//  - run: bash bsh/tst.sh player_spawn (intermittent bugs: --repeat 5)
const double zox_tst_spawn_settle = 3.0;
void zox_tst_player_spawn_setup() {
    zox_tst_level_setup();
    terrain_lod_near = 0;
}
double zox_tst_spawn_seen = 0;
double zox_tst_spawn_start = 0;
uint zox_tst_spawn_drawn = 0;       // skeleton meshes drawn when the character spawned
byte zox_tst_spawn_settled = 0;
uint zox_tst_spawn_mesh_work = 0;
uint zox_tst_spawn_visible = 0;
uint zox_tst_spawn_near = 0;
uint zox_tst_spawn_meshes_visible = 0;
uint zox_tst_spawn_meshes_required = 0;
byte zox_tst_spawn_terrain_loading = 0;

void zox_tst_spawn_mesh_work_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_tst_spawn_mesh_work += zox_has(e, ChunkMesh);
    }
}

// the voxel at a world block position, -1 if its chunk isn't loaded
static inline int zox_tst_terrain_voxel(ecs* world, entity terrain, int3 block) {
    return terrain_voxel_at(world, terrain, block);
}

// logs the state of the camera's terrain column, so a stalled spawn shows what it waits on
void zox_tst_spawn_dump_column(ecs* world, entity terrain, int3 column) {
    // near chunks stuck generating, and their tunk's generation state
    int stuck = 0;
    iter it2 = zox_children(world, terrain);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            const entity c = it2.entities[j];
            if (!zox_has(c, Chunk3) || !zox_has(c, Generating) || !zox_has(c, RenderDistance) || zox_getv(c, RenderDistance) > terrain_lod_near) {
                continue;
            }
            if (stuck++ >= 24) {
                continue;
            }
            const entity t = zox_get_link(world, c, TunkLink);
            const int3 p = zox_getv(c, ChunkPosition);
            zox_log("[tst]   generating [%s] at [%ix%ix%i] work left [%i] depth [%i] distance [%i] tunk [%s] tunk work left [%i] tunk_lod [%i]",
                zox_getn(c), p.x, p.y, p.z, zox_getv(c, GenerateCounter), zox_getv(c, NodeDepth), zox_getv(c, RenderDistance),
                zox_valid(t) ? zox_getn(t) : "none",
                zox_valid(t) && zox_has(t, GenerateCounter) ? zox_getv(t, GenerateCounter) : -1,
                zox_valid(t) && zox_has(t, TunkLod) ? zox_getv(t, TunkLod) : -1);
        }
    }
    zox_log("[tst]   near chunks generating [%i]", stuck);
    const TerrainSpawnQueue* queue = zox_get(terrain, TerrainSpawnQueue);
    const TunkLinks* tunks = zox_get(terrain, TunkLinks);
    const ChunkLinks* chunks = zox_get(terrain, ChunkLinks);
    const entity tunk = int2_hashmap_get(tunks->value, (int2) { column.x, column.z });
    zox_log("[tst] column [%ix%i] queue [%i] tunks [%i] chunks [%i] tunk [%s] valid [%i] loading [%i]",
        column.x, column.z, (int) queue->count, count_int2_hashmap(tunks->value), count_int3_hashmap(chunks->value),
        zox_valid(tunk) ? zox_getn(tunk) : "none", zox_valid(tunk), zox_has(terrain, Loading));
    // near columns with no tunk, i.e. never queued or dropped from the queue
    for (int dx = -terrain_lod_near; dx <= terrain_lod_near; dx++) {
        for (int dz = -terrain_lod_near; dz <= terrain_lod_near; dz++) {
            const int2 p2 = (int2) { column.x + dx, column.z + dz };
            if (!zox_valid(int2_hashmap_get(tunks->value, p2))) {
                zox_log("[tst]   near column [%ix%i] has no tunk (queued [%i])", p2.x, p2.y, get_TerrainSpawnQueue((TerrainSpawnQueue*) queue, p2, stream_level_tunk) != NULL);
            }
        }
    }
    for (int k = 0; k < (int) queue->count && k < 5; k++) {
        const TerrainSpawnUpdate u = queue->ptr[k];
        zox_log("[tst]   queued [%ix%i] distance [%i] level [%i] tunk [%llu]", u.position.x, u.position.y, u.distance, u.level, (unsigned long long) u.tunk);
    }
    for (int y = render_distance_y; y >= -render_distance_y; y--) {
        const entity chunk = int3_hashmap_get(chunks->value, (int3) { column.x, y, column.z });
        if (!zox_valid(chunk)) {
            zox_log("[tst]   chunk y [%i] missing (hashmap [%llu])", y, (unsigned long long) chunk);
            continue;
        }
        int solid = 0;
        const byte depth = zox_getv(chunk, NodeDepth);
        const int length = octree_size(depth);
        const VoxelNode* voxels = zox_get(chunk, VoxelNode);
        for (int x = 0; x < length; x++) for (int yy = 0; yy < length; yy++) for (int z = 0; z < length; z++) {
            solid += getv_VoxelNode(voxels, depth, (byte3) { x, yy, z }) != 0;
        }
        zox_log("[tst]   chunk y [%i] [%s] depth [%i] solid [%i/%i] generate work left [%i]",
            y, zox_getn(chunk), depth, solid, length * length * length,
            zox_has(chunk, Generating) ? zox_getv(chunk, GenerateCounter) : -1);
    }
}

static inline entity zox_tst_spawn_character(ecs* world) {
    const entity player = dbg_player;
    if (!zox_valid(player)) {
        return 0;
    }
    const entity character = zox_get_link(world, player, CharacterLink);
    return zox_valid(character) && zox_has(character, Position3D) ? character : 0;
}

entity zox_tst_player_character(ecs* world) {
    return zox_tst_spawn_character(world);
}

byte zox_tst_player_spawn_standing(ecs* world, entity character) {
    if (!zox_valid(local_terrain) || !zox_has(character, Grounded) || zox_getv(character, Grounded) != ground_state_grounded) {
        return 0;
    }
    const float scale = zox_getv(local_terrain, BlockScale);
    const byte depth = zox_getv(local_terrain, NodeDepth);
    const float3 position = zox_getv(character, Position3D);
    const float epsilon = scale * 0.0001f + 0.000001f;
    const int3 block = real_position_to_block_position((float3) { position.x, position.y + epsilon, position.z }, scale);
    const int3 chunk_position = block_position_to_chunk_position(block, depth);
    const ChunkLinks* chunks = zox_get(local_terrain, ChunkLinks);
    const entity chunk = int3_hashmap_get(chunks->value, chunk_position);
    if (!zox_valid(chunk) || !zox_has(chunk, VoxelNode)) {
        return 0;
    }
    const int length = octree_size(depth);
    const byte3 local = {
        block.x - chunk_position.x * length,
        block.y - chunk_position.y * length,
        block.z - chunk_position.z * length
    };
    if (getv_VoxelNode(zox_get(chunk, VoxelNode), depth, local)) {
        return 0;
    }
    for (int i = 1; i <= 4; i++) {
        if (zox_tst_terrain_voxel(world, local_terrain, (int3) { block.x, block.y - i, block.z }) > 0) {
            return 1;
        }
    }
    return 0;
}

// the realm's work before a new player is placed (player_town_finder_system): textures and regions generating (core
//  Generating, both)
//  - a loaded machine, far 16, spent over a minute here with no chunk yet (tst aesthetic_town stalled)
static inline int zox_tst_spawn_realm_work(ecs* world) {
    return zox_count_types(Generating);
}

byte zox_tst_player_spawn_ready(ecs* world) {
    if (zox_tst_void) {
        return zox_tst_void_player_ready(world);
    }
    zox_tst_skip_fade(world, local_game);
    if (!zox_tst_spawn_start) {
        zox_tst_spawn_start = zox_current_time;
    }
    zox_tst_waiting = "the player's character to spawn in the terrain";
    if (!zox_tst_spawn_character(world)) {
        // streaming state in the waiting message, so a stall shows where it's stuck
        static char waiting[512];
        const entity camera = zox_valid(dbg_player) ? zox_get_link(world, dbg_player, CameraLink) : 0;
        if (zox_valid(camera) && zox_valid(local_terrain) && zox_has(camera, StreamPosition)) {
            const float scale = zox_getv(local_terrain, BlockScale);
            const int length = octree_size(zox_getv(local_terrain, NodeDepth));
            const int3 camera_chunk = real_position_to_chunk_position(zox_getv(camera, Position3D), length, scale);
            const int3 stream = zox_getv(camera, StreamPosition);
            snprintf(waiting, sizeof(waiting),
                "the player's character to spawn (camera chunk [%ix%ix%i] stream [%ix%ix%i] dirty [%i] level [%i] player state [%i] blocked [%s] lod far [%i] y [%i] stream [%s])",
                camera_chunk.x, camera_chunk.y, camera_chunk.z,
                stream.x, stream.y, stream.z,
                zox_tst_stream_dirty(world, camera),
                zox_getv(camera, StreamerLevel),
                zox_getv(dbg_player, PlayerState),
                zox_player_spawn_blocked, terrain_lod_far, render_distance_y, zox_stream_end_status);
            zox_tst_waiting = waiting;
            // once, when streaming stopped: why the camera's column has no spawn position
            //  - once per test, 15s in (a stall fails the test 20s after its last progress)
            static byte dumped = 0;
            if (!dumped && zox_current_time - zox_tst_spawn_start > 15) {
                dumped = 1;
                zox_tst_spawn_dump_column(world, local_terrain, camera_chunk);
            }
        }
        // progress: chunks streamed in, chunks finishing generation, the most near chunks loaded yet, and cumulative
        //  chunk mesh uploads queued. The most handles neighbours' rebuilds dipping the loaded count; the mesh counter
        //  sees their work through such a dip (web in ci), without treating a loaded-count oscillation alone as progress.
        //  Far land can take a minute to load, tst aesthetic_town.
        if (zox_valid(local_terrain) && zox_has(local_terrain, ChunkLinks)) {
            static uint loaded_most = 0;
            if (zox_stream_end_loaded > loaded_most) {
                loaded_most = zox_stream_end_loaded;
            }
            const ChunkLinks* chunks = zox_get(local_terrain, ChunkLinks);
            const int count = count_int3_hashmap(chunks->value);
            const int generating = zox_count_types(GenerateLandfill);   // chunks still to fill
            zox_tst_progress(count * 100000000.0 + loaded_most * 10000.0 + generating + zox_tst_spawn_mesh_work +
                zox_tst_spawn_realm_work(world) / 1024.0);
        }
        return 0;
    }
    if (!zox_tst_spawn_seen) {
        zox_tst_spawn_seen = zox_current_time;
        zox_tst_spawn_terrain_loading = zox_valid(local_terrain) && zox_has(local_terrain, Loading);
        zox_tst_spawn_visible = zox_stream_end_loaded;
        zox_tst_spawn_near = zox_stream_end_near;
        if (zox_valid(local_terrain)) {
            iter chunks = zox_children(world, local_terrain);
            while (zox_children_next(chunks)) {
                for (int i = 0; i < chunks.count; i++) {
                    const entity chunk = chunks.entities[i];
                    if (!zox_has(chunk, Chunk3) || !zox_has(chunk, RenderDistance) ||
                        zox_getv(chunk, RenderDistance) > terrain_lod_near || !chunk_needs_mesh(world, chunk))
                    {
                        continue;
                    }
                    zox_tst_spawn_meshes_required++;
                    zox_tst_spawn_meshes_visible += !chunk_meshes_loading(world, chunk);
                }
            }
        }
        zox_tst_spawn_drawn = zox_drawn_skeleton_meshes;
        zox_log("[tst] player character spawned after [%.1fs]", zox_tst_spawn_seen - zox_tst_spawn_start);
    }
    // settled: playing (its controls on, the game's ui spawned at play begin), standing on the ground and its body
    //  drawn; the old fixed settle is the cap, so a test whose player never stands (mid air, coop's others) waits as
    //  before
    //  - once settled it stays so: the test then moves, jumps or pauses it
    if (zox_tst_spawn_settled) {
        return 1;
    }
    zox_tst_waiting = "the player's character to settle (playing, standing, its body drawn)";
    const entity character = zox_tst_spawn_character(world);
    if (zox_getv(dbg_player, PlayerState) == zox_player_state_playing && zox_drawn_skeleton_meshes > zox_tst_spawn_drawn &&
        zox_tst_player_spawn_standing(world, character))
    {
        zox_log("[tst] player character settled after [%.2fs]", zox_current_time - zox_tst_spawn_seen);
        zox_tst_spawn_settled = 1;
    } else if (zox_current_time - zox_tst_spawn_seen >= zox_tst_spawn_settle) {
        zox_log("[tst] player character not settled in [%.1fs], going on", zox_tst_spawn_settle);
        zox_tst_spawn_settled = 1;
    }
    return zox_tst_spawn_settled;
}

// local coop (--splitscreen): both players' characters spawned and playing (tst coop_*, coop_map_markers)
byte zox_tst_coop_playing(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    zox_tst_waiting = "the second player playing";
    return players_playing >= 2 && zox_getv(zox_players[1], PlayerState) == zox_player_state_playing &&
        zox_valid(zox_get_link(world, zox_players[1], CharacterLink));
}

// pipeline_syncs: in game with a sound playing, flecs leaves systems with nothing to run on out of the pipeline
static byte zox_tst_pipeline_syncs_ready(ecs* world) {
    static entity sound;
    static int frames;
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    if (!sound) {
        // mixed as with an audio device, tests in the background open none
        nosounds = 0;
        audio_enabled = 1;
        sound = spawn_sound_generated(world, prefab_sound_generated, instrument_piano, 220, 2, 0.1f);
    }
    zox_tst_waiting = "a sound to play";
    // the frame after, the pipeline has its systems
    return zox_valid(sound) && zox_has(sound, SoundPlaying) && ++frames > 2;
}

// the region of the player's column (tst town_enter, npcs_after_load, home_door and the town game tests)
entity zox_tst_player_region(ecs* world) {
    const entity character = zox_tst_player_character(world);
    const entity terrain = zox_get_link(world, character, TerrainLink);
    const int chunk_length = octree_size(zox_getv(terrain, NodeDepth));
    const int3 chunk = real_position_to_chunk_position(zox_getv(character, Position3D), chunk_length, zox_getv(terrain, BlockScale));
    const entity tunk = int2_hashmap_get(zox_get(terrain, TunkLinks)->value, (int2) { chunk.x, chunk.z });
    return zox_valid(tunk) ? zox_get_link(world, tunk, RegionLink) : 0;
}

// the tests, after the player fixtures they wait on
#include "wheel.c"
#include "split.c"
#include "punch.c"
#include "tooltip_flick.c"
extern char zox_screenshot_request[256];
#include "music.c"
#include "crouch.c"
#include "walk_bob.c"
#include "auto_jump.c"
#include "walk_view.c"
#include "fall_view.c"
#include "view_hits.c"
#include "camera_walk.c"
#include "jump_tap.c"
#include "jump_uneven.c"
#include "physics_turn.c"
#include "physics_turn_gravity.c"
#include "physics_turn_steps.c"
#include "orbit_drag.c"
#include "spawn_gate.c"

byte zox_tst_player_spawn_stand_ready(ecs* world) {
    if (!zox_tst_spawn_character(world)) {
        zox_tst_player_spawn_ready(world);
        return 0;
    }
    zox_tst_waiting = "the player's character to be grounded, outside solid blocks and above ground";
    return zox_tst_player_spawn_standing(world, zox_tst_spawn_character(world));
}

void zox_tst_player_spawn_check(ecs* world) {
    // meshes lit older than their sides are rebuilt (build_smooth_lights_system), how many
    zox_log("[tst] [metric] stale meshes rebuilt when lit [%u]", zox_smooth_lights_stale);
    const entity character = zox_tst_spawn_character(world);
    zox_tst_check(character, "player character is gone after settling");
    if (!character) {
        return;
    }
    const entity terrain = local_terrain;
    zox_tst_check(zox_valid(terrain), "no terrain");
    if (!zox_valid(terrain)) {
        return;
    }
    const float3 position = zox_getv(character, Position3D);
    const float scale = zox_getv(terrain, BlockScale);
    const byte depth = zox_getv(terrain, NodeDepth);
    const int length = octree_size(depth);
    const float lowest = -(render_distance_y + 1) * length * scale;
    zox_log("[tst] character [%s] at [%.6fx%.6fx%.6f], world bottom [%.1f]",
        zox_getn(character), position.x, position.y, position.z, lowest);
    zox_tst_check(isfinite(position.x) && isfinite(position.y) && isfinite(position.z), "character position isn't finite");
    zox_tst_check(position.y > lowest, "character fell out of the world, y [%.1f] below [%.1f]", position.y, lowest);
    // an origin resting exactly on a block's upper face isn't inside it; sample just above that numerical boundary
    const float epsilon = scale * 0.0001f + 0.000001f;
    const int3 block = real_position_to_block_position((float3) { position.x, position.y + epsilon, position.z }, scale);
    const int3 chunk_position = block_position_to_chunk_position(block, depth);
    const ChunkLinks* chunks = zox_get(terrain, ChunkLinks);
    const entity chunk = int3_hashmap_get(chunks->value, chunk_position);
    zox_tst_check(zox_valid(chunk), "no chunk under the character at [%ix%ix%i]", chunk_position.x, chunk_position.y, chunk_position.z);
    if (!zox_valid(chunk)) {
        return;
    }
    const byte3 local = {
        block.x - chunk_position.x * length,
        block.y - chunk_position.y * length,
        block.z - chunk_position.z * length
    };
    const VoxelNode* voxels = zox_get(chunk, VoxelNode);
    const byte voxel = getv_VoxelNode(voxels, depth, local);
    zox_tst_check(!voxel, "character is inside a solid block [%i] at [%ix%ix%i]", voxel, block.x, block.y, block.z);
    // standing on ground, not floating or mid fall: a solid block close under it
    const int ground_range = 4;
    int ground = 0;
    for (int i = 1; i <= ground_range && !ground; i++) {
        const int under = zox_tst_terrain_voxel(world, terrain, (int3) { block.x, block.y - i, block.z });
        if (under > 0) {
            ground = i;
        }
    }
    zox_tst_check(ground, "character isn't standing on ground, no solid block within [%i] under [%ix%ix%i]",
        ground_range, block.x, block.y, block.z);
}

// tst: player_spawn_visible, proof that a real character appears only after every near chunk is meshed and visible
void zox_tst_player_spawn_visible_check(ecs* world) {
    zox_log("[tst] [metric] at the character's first spawn: loading [%i], visible near chunks [%u/%u], visible chunk meshes [%u/%u]",
        zox_tst_spawn_terrain_loading, zox_tst_spawn_visible, zox_tst_spawn_near,
        zox_tst_spawn_meshes_visible, zox_tst_spawn_meshes_required);
    zox_tst_check(zox_valid(zox_tst_spawn_character(world)), "no real player character spawned");
    zox_tst_check(!zox_tst_spawn_terrain_loading, "the character spawned before terrain's loading gate opened");
    zox_tst_check(zox_tst_spawn_near > 0 && zox_tst_spawn_visible == zox_tst_spawn_near,
        "the character spawned with only [%u] of [%u] near chunks visible", zox_tst_spawn_visible, zox_tst_spawn_near);
    zox_tst_check(zox_tst_spawn_meshes_required > 0 && zox_tst_spawn_meshes_visible == zox_tst_spawn_meshes_required,
        "the character spawned with only [%u] of [%u] required chunk meshes enabled and built",
        zox_tst_spawn_meshes_visible, zox_tst_spawn_meshes_required);
}

// tst: continue_game, continue -> load the newest save -> confirm, the player spawns in the terrain
//  - reuses load_games (its saves have no player.dat, so it places the player like a new game)
//  - then the same checks as player_spawn
byte zox_tst_continue_loaded = 0;
byte zox_tst_continue_confirmed = 0;

byte zox_tst_continue_game_ready(ecs* world) {
    if (!zox_tst_continue_loaded) {
        zox_tst_continue_loaded = zox_tst_load_games_ready(world);
        return 0;
    }
    if (!zox_tst_continue_confirmed) {
        zox_tst_waiting = "the realm menu";
        const entity player = dbg_player;
        const entity canvas = zox_get_link(world, player, CanvasLink);
        const entity menu = zox_get_child_by_id(world, canvas, zox_id(MenuRealm));
        if (!zox_valid(menu)) {
            return 0;
        }
        const entity button = zox_tst_find_click(world, menu, &button_event_menu_realm_confirm);
        zox_tst_check(button, "realm menu has no confirm button");
        if (!button) {
            return 1;
        }
        zox_tst_click(world, player, button);
        zox_tst_continue_confirmed = 1;
        zox_tst_spawn_start = zox_current_time;
        return 0;
    }
    return zox_tst_player_spawn_ready(world);
}

// tst: screenshot, saves what the player sees after spawning to tst/screenshot.png, a capture tool, not a check
//  - run it as a tool: bash bsh/tool.sh screenshot [--xr-sim] [--vulkan] (bsh/tools/screenshot.sh)
//  - zox_tst_screenshot=<file> names it, its format from its extension (.png or .bmp)
//  - waits for the player's character to stand in the terrain before the screenshot
//  - zox_tst_save=<realm folder> loads a copy of a real save instead (same place every run, for before / after)
//  - zox_tst_screenshot_menus=1: the player's game menus opened first (the ui's look: doc/design/ui.md)
extern char zox_screenshot_request[256];
byte zox_tst_screenshot_stage = 0;

static inline const char* zox_tst_screenshot_file() {
    const char* file = getenv("zox_tst_screenshot");
    return zox_tst_path(file && file[0] ? file : "screenshot.png");
}

byte zox_tst_screenshot_ready(ecs* world) {
    if (zox_tst_screenshot_stage == 0) {
        const char* real_save = getenv("zox_tst_save");
        const byte spawned = real_save && real_save[0] ?
            zox_tst_continue_game_ready(world) :
            zox_tst_player_spawn_ready(world);
        if (!spawned) {
            return 0;
        }
        zox_tst_screenshot_stage = 1;
        const char* menus = getenv("zox_tst_screenshot_menus");
        if (menus && menus[0] == '1') {
            toggle_game_menus(world, dbg_player);
            zox_tst_screenshot_stage = 3;
        }
    }
    if (zox_tst_screenshot_stage >= 3) {
        zox_tst_waiting = "the game menus open";
        if (++zox_tst_screenshot_stage < 3 + 40) {     // drawn and settled
            return 0;
        }
        zox_tst_screenshot_stage = 1;
    }
    zox_tst_waiting = "the screenshot to be written";
    zox_tst_progress(zox_tst_screenshot_stage);
    if (zox_tst_screenshot_stage == 1) {
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_screenshot_file());
        zox_tst_screenshot_stage = 2;
        return 0;
    }
    // saved at the end of the frame it was requested in
    return !zox_screenshot_request[0];
}

void zox_tst_screenshot_check(ecs* world) {
    (void) world;
    FILE* file = fopen(zox_tst_screenshot_file(), "rb");
    zox_tst_check(file, "no screenshot saved");
    if (file) {
        fclose(file);
    }
}

#include "touch_play.c"
#include "touch_punch.c"
#include "coop_continue.c"
#include "player_game_saves.c"
#include "journal_failed.c"
#include "coop_homes.c"
#include "navigator_inventory.c"
#include "gamepad_reconnect.c"
#include "gamepad_reconnect_keyboard.c"
#include "stick_deadzone.c"
#include "right_click.c"
#include "touch_actions.c"
#include "free_roam_pose.c"
#include "third_person.c"
#include "third_person_inputs.c"
#include "player_camera.c"
#include "move_feel.c"
#include "gpu_restore_game.c"
#include "coop_skybox.c"
#include "player_states.c"
#include "spawn_particles.c"
#include "view_bone.c"
#include "xr_stick_speed.c"
#ifndef zox_module_universe
#include "action_shortcuts.c"
#include "input_bindings.c"
#endif

void zox_tsts_controllers(ecs* world) {
    zox_tst_add("camera_view_bone", zox_tst_view_bone_ready, zox_tst_view_bone_check, 5);
    zox_tst_add("xr_stick_speed", zox_tst_xr_stick_speed_ready, zox_tst_xr_stick_speed_check, 5);
#ifndef zox_module_universe
    zox_tsts_player_states(world);
    zox_tst_add("action_shortcuts", zox_tst_action_shortcuts_ready, zox_tst_action_shortcuts_check, 30);
    zox_tst_set_setup("action_shortcuts", zox_tst_void_setup, 1);
    zox_tst_set_full("action_shortcuts");
    zox_tsts_input_bindings(world);
    zox_tst_add("spawn_particles", zox_tst_spawn_particles_ready, zox_tst_spawn_particles_check, 120);
    zox_tst_set_setup("spawn_particles", zox_tst_spawn_particles_setup, 0);
    zox_tsts_coop_skybox(world);
    zox_tst_add("gpu_restore_game", zox_tst_gpu_restore_game_ready, zox_tst_gpu_restore_game_check, 120);
    zox_tst_set_setup("gpu_restore_game", zox_tst_level_setup, 0);
    zox_tst_set_vulkan("gpu_restore_game");
#ifdef zox_android
#endif
    zox_tst_add("pipeline_syncs", zox_tst_pipeline_syncs_ready, zox_tst_pipeline_syncs_check, 120);
    zox_tst_set_setup("pipeline_syncs", zox_tst_level_setup, 0);  // the level turns no systems off
    zox_on_add(zox_tst_spawn_mesh_work_event, [none] rendering.MeshDirty);
    zox_tsts_third_person_moves(world);
    zox_tsts_move_feel(world);
    zox_tsts_music(world);
    zox_tsts_crouch(world);
    zox_tsts_walk_bob(world);
    zox_tsts_walk_view(world);
    zox_tsts_fall_view(world);
    zox_tsts_view_hits(world);
    zox_tsts_camera_walk(world);
    zox_tsts_jump_tap(world);
    zox_tsts_jump_uneven(world);
    zox_tsts_auto_jump(world);
    zox_tsts_physics_turn(world);
    zox_tsts_coop_homes(world);
    zox_tst_add("player_spawn", zox_tst_player_spawn_stand_ready, zox_tst_player_spawn_check, 60);
    zox_tst_set_setup("player_spawn", zox_tst_player_spawn_setup, 0);
    zox_tst_add("player_spawn_visible", zox_tst_player_spawn_ready, zox_tst_player_spawn_visible_check, 60);
    zox_tst_set_game("player_spawn_visible");
    zox_tst_set_setup("player_spawn_visible", zox_tst_player_spawn_setup, 0);
    zox_tst_add("continue_game", zox_tst_continue_game_ready, zox_tst_player_spawn_check, 90);
    zox_tst_set_setup("continue_game", zox_tst_load_games_setup, 1);
    zox_tst_set_game("continue_game");
    zox_tst_add("navigator_inventory", zox_tst_navigator_inventory_ready, zox_tst_navigator_inventory_check, 120);
    zox_tst_set_setup("navigator_inventory", zox_tst_level_setup, 0);
    zox_tst_set_game("navigator_inventory");
#endif
    zox_tsts_character_saves(world);
    zox_tsts_journal_frame(world);
    zox_tsts_player_spawn_gate(world);
    zox_tst_add("physics_turn_gravity", zox_tst_physics_turn_gravity_ready, zox_tst_physics_turn_gravity_check, 30);
    zox_tst_set_setup("physics_turn_gravity", NULL, 1);
    zox_tst_add("physics_turn_steps", zox_tst_physics_turn_steps_ready, zox_tst_physics_turn_steps_check, 30);
    zox_tst_set_setup("physics_turn_steps", NULL, 1);
    zox_tst_add("orbit_drag", zox_tst_orbit_drag_ready, zox_tst_orbit_drag_check, 30);
    zox_tst_set_setup("orbit_drag", NULL, 1);
    zox_tst_add("stick_deadzone", zox_tst_stick_deadzone_ready, zox_tst_stick_deadzone_check, 30);
    zox_tst_set_setup("stick_deadzone", NULL, 1);
    zox_tst_add("right_click", zox_tst_stick_deadzone_ready, zox_tst_right_click_check, 30);
    zox_tst_set_setup("right_click", NULL, 1);
#ifndef zox_module_universe
    zox_tst_add("coop_gamepad_reconnect", zox_tst_coop_gamepad_reconnect_ready, zox_tst_coop_gamepad_reconnect_check, 90);
    zox_tst_set_setup("coop_gamepad_reconnect", zox_tst_coop_level_setup, 0);
    zox_tsts_gamepad_reconnect_keyboard(world);
    zox_tst_add("coop_respawn_navigator", zox_tst_navigator_inventory_ready, zox_tst_navigator_inventory_check, 180);
    zox_tst_set_setup("coop_respawn_navigator", zox_tst_coop_respawn_navigator_setup, 0);
    zox_tst_set_game("coop_respawn_navigator");
    zox_tst_add("coop_navigator", zox_tst_navigator_inventory_ready, zox_tst_navigator_inventory_check, 120);
    zox_tst_set_setup("coop_navigator", zox_tst_coop_navigator_setup, 0);
    zox_tst_set_game("coop_navigator");
    zox_tst_add("coop_continue", zox_tst_coop_continue_ready, zox_tst_coop_continue_check, 120);
    zox_tst_set_setup("coop_continue", zox_tst_coop_continue_setup, 1);
    zox_tst_add("player_game_saves", zox_tst_player_game_saves_ready, zox_tst_player_game_saves_check, 180);
    zox_tst_set_args("player_game_saves", "--window 128x128");
    zox_tst_set_setup("player_game_saves", zox_tst_player_game_saves_setup, 1);
    zox_tst_set_app("player_game_saves");
    zox_tst_set_manual("player_game_saves");
    zox_tst_add("player_game_saves_npcs", zox_tst_player_game_saves_ready, zox_tst_player_game_saves_check, 180);
    zox_tst_set_args("player_game_saves_npcs", "--window 128x128");
    zox_tst_set_setup("player_game_saves_npcs", zox_tst_player_game_saves_npcs_setup, 1);
    zox_tst_set_app("player_game_saves_npcs");
    zox_tst_set_manual("player_game_saves_npcs");
    zox_tst_add("player_save_lost", zox_tst_player_game_saves_ready, zox_tst_player_game_saves_check, 180);
    zox_tst_set_args("player_save_lost", "--window 128x128");
    zox_tst_set_setup("player_save_lost", zox_tst_player_save_lost_setup, 1);
    zox_tst_set_manual("player_save_lost");
    zox_tst_set_app("player_save_lost");
    zox_tst_add("journal_failed", zox_tst_journal_failed_ready, zox_tst_journal_failed_check, 180);
    zox_tst_set_args("journal_failed", "--window 128x128");
    zox_tst_set_setup("journal_failed", zox_tst_journal_failed_setup, 1);
    zox_tst_set_app("journal_failed");
    zox_tst_set_manual("journal_failed");
    zox_tst_add("coop_join_continue", zox_tst_coop_continue_ready, zox_tst_coop_join_continue_check, 150);
    zox_tst_set_setup("coop_join_continue", zox_tst_coop_join_continue_setup, 1);
    zox_tst_add("screenshot", zox_tst_screenshot_ready, zox_tst_screenshot_check, 90);
    zox_tst_set_tool("screenshot");    // bsh/tools/screenshot.sh
    const char* real_save = getenv("zox_tst_save");
    if (real_save && real_save[0]) {
        zox_tst_set_setup("screenshot", zox_tst_load_games_setup, 1);
    }
    (void) world;
    zox_tst_add("action_wheel", zox_tst_action_wheel_ready, zox_tst_action_wheel_check, 60);
    zox_tst_set_setup("action_wheel", zox_tst_level_setup, 0);
    zox_tst_add("item_split", zox_tst_item_split_ready, zox_tst_item_split_check, 90);
    zox_tst_add("resume_no_punch", zox_tst_resume_no_punch_ready, zox_tst_resume_no_punch_check, 90);
    // game flow (play, pause, the pause menu's buttons), timed out in ci waiting for the pause menu (2026-11-29):
    //  game tests until their checks get a test of their own
    zox_tst_set_game("item_split");
    zox_tst_set_game("resume_no_punch");
    zox_tst_add("touch_play", zox_tst_touch_play_ready, zox_tst_touch_play_check, 120);
    // the test level: no towns, it spawned at its home facing a wall now and then (walked [0.35])
    zox_tst_set_setup("touch_play", zox_tst_touch_play_setup, 0);
    zox_tst_set_game("touch_play");
    zox_tst_add("touch_punch", zox_tst_touch_punch_ready, zox_tst_touch_punch_check, 120);
    zox_tst_set_setup("touch_punch", zox_tst_touch_punch_setup, 0);
    zox_tst_set_game("touch_punch");
    zox_tst_add("third_person_inputs", zox_tst_third_person_inputs_ready, zox_tst_third_person_inputs_check, 120);
    // game flow, failing (doc/todo/bugs.md, Game tests to reduce): a game test till its check has a minimal test
    zox_tst_set_game("third_person_inputs");
    zox_tst_set_setup("third_person_inputs", zox_tst_level_setup, 0);
    zox_tst_add("touch_actions", zox_tst_touch_actions_ready, zox_tst_touch_actions_check, 90);
    zox_tst_set_setup("touch_actions", zox_tst_player_spawn_setup, 0);
    zox_tst_set_args("touch_actions", "--window 640x360");  // buttons apart enough to drag between
    zox_tst_set_app("touch_actions");
    zox_tst_add("tooltip_flick", zox_tst_tooltip_flick_ready, zox_tst_tooltip_flick_check, 90);
    zox_tst_set_setup("tooltip_flick", NULL, 1);
    zox_tst_add("free_roam_pose", zox_tst_free_roam_pose_ready, zox_tst_free_roam_pose_check, 60);
    zox_tst_set_setup("free_roam_pose", zox_tst_void_setup, 1);    // the body alone, in the void
    zox_tst_add("player_camera", zox_tst_player_camera_ready, zox_tst_player_camera_check, 60);
    zox_tst_set_setup("player_camera", zox_tst_void_setup, 1);
    static const char* app_tests[] = {
        "action_wheel", "auto_jump", "coop_continue", "coop_gamepad_reconnect", "coop_join_continue", "coop_skybox",
        "crouch", "free_roam_pose", "gamepad_reconnect_keyboard", "gpu_restore_game", "move_feel",
        "move_feel_10fps", "music_crossfade", "pipeline_syncs", "player_camera", "player_spawn", "player_states", "screenshot",
        "spawn_particles", "third_person_moves", "tooltip_flick",
    };
    for (uint i = 0; i < sizeof(app_tests) / sizeof(*app_tests); i++) {
        zox_tst_set_app(app_tests[i]);
    }
#endif
}
