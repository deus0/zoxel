// tst: home_ground, one real home built through its tunk map, landfill and town-wall stages meets the ground at its door
//  - one chunk column, a known height of 20, one region/town/home; no player, streaming or generated world
//  - home_ground_view is the same fixture with a 45-degree front capture for manual inspection
static byte zox_tst_hg_stage, zox_tst_hg_visual;
static entity zox_tst_hg_terrain, zox_tst_hg_tunk, zox_tst_hg_home, zox_tst_hg_chunk, zox_tst_hg_upper, zox_tst_hg_camera;
static uint zox_tst_hg_render_pass;
static uint zox_tst_hg_drawn;
static const int zox_tst_hg_ground = 20;

static void zox_tst_hg_texture_color(ecs* world, entity texture, color fill) {
    TextureData* data = zox_getm(texture, TextureData);
    generate_texture_fill(data->value, int2_single(4), fill);
    zox_add(texture, TextureDirty);
}

static void zox_tst_hg_visual_colors(ecs* world, entity terrain) {
    const entity realm = zox_get_parent(world, terrain);
    const color blue = { 70, 130, 230, 255 };
    zox_tst_hg_texture_color(world, zox_get_link(world, realm, Tilemap), blue);
    const entity bricks = zox_get_child_by_id(world, realm, zox_id(BlockBricks));
    const entity texture = zox_valid(bricks) ? zox_get_child_by_id(world, bricks, zox_id(Texture)) : 0;
    if (zox_valid(texture)) {
        zox_tst_hg_texture_color(world, texture, blue);
    }
    const entity door = zox_get_child_by_id(world, realm, zox_id(BlockDoor));
    const entity model = zox_valid(door) ? zox_get_link(world, door, ModelLink) : 0;
    if (zox_valid(model)) {
        const color green = { 50, 220, 110, 255 };
        zox_setv(model, Color, green);
        if (zox_has(model, ColorRGBs)) {
            ColorRGBs* colors = zox_getm(model, ColorRGBs);
            for (int i = 0; i < colors->length; i++) {
                colors->value[i] = color_to_color_rgb(green);
            }
            zox_add(model, VoxelNodeDirty);
        }
    }
}

static void zox_tst_home_ground_setup() {
    zox_tst_hg_stage = 0;
    zox_tst_hg_visual = 0;
    zox_tst_hg_terrain = zox_tst_hg_tunk = zox_tst_hg_home = zox_tst_hg_chunk = zox_tst_hg_upper = zox_tst_hg_camera = 0;
}

static void zox_tst_home_ground_view_setup() {
    zox_tst_home_ground_setup();
    zox_tst_hg_visual = 1;
    noskybox = 1;
    fog_density = 0;
}

static entity zox_tst_hg_door_vode(ecs* world) {
    const TownHome home = town_home(world, zox_tst_hg_home);
    const int2 door = int2_add(home.center, build_turn(home.facing, 0, home_half_local(&home).y));
    byte3 local;
    const entity chunk = terrain_chunk_local(world, zox_tst_hg_terrain, (int3) { door.x, home.floor + 2, door.y }, &local);
    if (!zox_valid(chunk) || !zox_has(chunk, VoxelNode)) {
        return 0;
    }
    const VoxelNode* node = get_VoxelNode(zox_get(chunk, VoxelNode), zox_getv(chunk, NodeDepth), local);
    return node && is_linked_VoxelNode(node) ? get_entity_VoxelNode(node) : 0;
}

static byte zox_tst_home_ground_ready(ecs* world) {
    zox_tst_progress(zox_tst_hg_stage);
    if (zox_tst_hg_stage == 0) {
        zox_tst_hg_terrain = zox_tst_world_ready(world);
        if (!zox_tst_hg_terrain) {
            return 0;
        }
        if (zox_tst_hg_visual) {
            zox_tst_hg_visual_colors(world, zox_tst_hg_terrain);
        }
        const byte depth = zox_getv(zox_tst_hg_terrain, NodeDepth);
        const int length = octree_size(depth);
        entity region = 0;
        for (int x = -1; x <= 0; x++) for (int y = -1; y <= 0; y++) {
            const int2 region_position = { x, y };
            const entity current = spawn_region(world, prefab_region, zox_tst_hg_terrain, 666 + x * 31 + y, region_position,
                int2_one, int2_scale1(region_position, length * region_dividor), int2_single(length * region_dividor));
            zox_setv(current, GenerateRegion, 0);
            int2_hashmap_add(zox_get_mut(zox_tst_hg_terrain, RegionLinks)->value, region_position, current);
            if (!x && !y) {
                region = current;
            }
        }
        const entity town = spawn_town(world, prefab_town, region, 666, (int2) { 8, 8 }, (byte2) { 12, 12 }, 4, 1);
        zox_setv(town, GenerateTown, 0);
        if (zox_tst_hg_visual) {
            zox_add(town, TownWallsDisabled);
        }
        zox_tst_hg_home = spawn_home(world, prefab_home, town, 666, (int2) { 8, 8 }, (byte2) { 6, 6 },
            home_floor_level(zox_tst_hg_ground), 0);
        zox_tst_hg_tunk = spawn_tunk(world, prefab_tunk2, zox_tst_hg_terrain, region, int2_zero, 0, depth);
        HeightMap* heights = zox_getm(zox_tst_hg_tunk, HeightMap);
        BiomeMap* biomes = zox_getm(zox_tst_hg_tunk, BiomeMap);
        TownMap* towns = zox_getm(zox_tst_hg_tunk, TownMap);
        VegetationMap* vegetation = zox_getm(zox_tst_hg_tunk, VegetationMap);
        resize_HeightMap(heights, length * length);
        resize_BiomeMap(biomes, length * length);
        resize_TownMap(towns, length * length);
        resize_VegetationMap(vegetation, length * length);
        for (int i = 0; i < length * length; i++) {
            heights->value[i] = zox_tst_hg_ground;
            biomes->value[i] = 0;
            towns->value[i] = 0;
            vegetation->value[i] = 0;
        }
        zox_setv(zox_tst_hg_tunk, GenerateTunk, zox_generate_tunk_towns);
        zox_tst_hg_chunk = spawn_chunk3_parent_chunk(world, prefab_chunk_lit, zox_tst_hg_terrain, int3_zero, depth);
        zox_add(zox_tst_hg_chunk, TerrainChunk);
        zox_add(zox_tst_hg_chunk, BottomChunk);
        zox_set_link(world, zox_tst_hg_chunk, TunkLink, zox_tst_hg_tunk);
        zox_tst_hg_upper = spawn_chunk3_parent_chunk(world, prefab_chunk_lit, zox_tst_hg_terrain, int3_up, depth);
        zox_add(zox_tst_hg_upper, TerrainChunk);
        zox_add(zox_tst_hg_upper, SunnyChunk);
        zox_set_link(world, zox_tst_hg_upper, TunkLink, zox_tst_hg_tunk);
    } else if (zox_tst_hg_stage == 1) {
        zox_tst_waiting = "the one tunk's home map";
        const byte generated = zox_getv(zox_tst_hg_tunk, GenerateTunk);
        static char waiting[160];
        const entity region = zox_get_link(world, zox_tst_hg_tunk, RegionLink);
        const entity town = zox_get_parent(world, zox_tst_hg_home);
        Highways highways;
        highways_begin(&highways, world, zox_tst_hg_terrain, int2_zero);
        int2 ends[highway_ends_max_tunk];
        const int terrain_length = octree_size(zox_getv(zox_tst_hg_terrain, NodeDepth));
        const int highway_count = highways_in_box(&highways, int2_zero, int2_single(terrain_length - 1), ends, highway_ends_max_tunk);
        snprintf(waiting, sizeof(waiting), "the one tunk's home map: tunk [%i] region [%i] town [%i] highway waiting [%i] ends [%i]",
            generated, zox_getv(region, GenerateRegion), zox_getv(town, GenerateTown), highways.waiting, highway_count);
        zox_tst_waiting = waiting;
        if (generated != zox_generate_tunk_end && generated != 0) {
            return 0;
        }
        zox_setv(zox_tst_hg_chunk, GenerateChunk, zox_generate_terrain_landfill);
        zox_setv(zox_tst_hg_upper, GenerateChunk, zox_generate_terrain_landfill);
    } else if (zox_tst_hg_stage == 2) {
        zox_tst_waiting = "the home's landfill, walls and mesh";
        if (!zox_valid(zox_tst_hg_chunk)) {
            return 0;
        }
        if ((zox_has(zox_tst_hg_chunk, GenerateChunk) && zox_getv(zox_tst_hg_chunk, GenerateChunk)) ||
            (zox_has(zox_tst_hg_upper, GenerateChunk) && zox_getv(zox_tst_hg_upper, GenerateChunk)))
        {
            return 0;
        }
    } else if (zox_tst_hg_stage == 3 && zox_tst_hg_visual) {
        const float scale = zox_getv(zox_tst_hg_terrain, BlockScale);
        const float3 target = { 8.5f * scale, (zox_tst_hg_ground + 2) * scale, 11.5f * scale };
        const float3 eye = float3_add(target, (float3) { 12 * scale, 8 * scale, 12 * scale });
        apply_post_processing_setting(world, main_app, 0);
        zox_tst_hg_camera = spawn_viewport_camera(world, main_app, eye, camera_look_at(eye, target), 60, viewport_grid_cell(0, 1, 1));
        zox_tst_hg_render_pass = zox_tst_camera_render_passes;
        zox_tst_hg_drawn = zox_drawn_chunks;
        nohud = 1;
    } else if (zox_tst_hg_stage == 4 && zox_tst_hg_visual) {
        if (zox_tst_chunks_busy(world, zox_tst_hg_terrain) || zox_tst_camera_render_passes <= zox_tst_hg_render_pass ||
            zox_drawn_chunks <= zox_tst_hg_drawn) {
            return 0;
        }
        if (!zox_valid(zox_tst_hg_door_vode(world))) {
            zox_tst_waiting = "the doorway's block vox";
            return 0;
        }
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("home_ground.ppm"));
    } else if (zox_tst_hg_stage == 5 && zox_tst_hg_visual) {
        return !zox_screenshot_request[0];
    } else if (!zox_tst_hg_visual) {
        return 1;
    }
    zox_tst_hg_stage++;
    return 0;
}

static void zox_tst_home_ground_check(ecs* world) {
    (void) world;
    const entity linked = int3_hashmap_get(zox_get(zox_tst_hg_terrain, ChunkLinks)->value, int3_zero);
    zox_log("[tst] home_ground chunk [%i] linked [%i] voxel data [%i/%i]", zox_valid(zox_tst_hg_chunk), zox_valid(linked),
        zox_has(zox_tst_hg_chunk, VoxelNode), zox_valid(linked) && zox_has(linked, VoxelNode));
    const TownHome home = town_home(world, zox_tst_hg_home);
    const int2 half = home_half_local(&home);
    const int2 door = int2_add(home.center, build_turn(home.facing, 0, half.y));
    const int2 outside = int2_add(home.center, build_turn(home.facing, 0, half.y + 1));
    const int floor = terrain_voxel_at(world, zox_tst_hg_terrain, (int3) { home.center.x, zox_tst_hg_ground, home.center.y });
    const int ground = terrain_voxel_at(world, zox_tst_hg_terrain, (int3) { outside.x, zox_tst_hg_ground, outside.y });
    const int door_bottom = terrain_voxel_at(world, zox_tst_hg_terrain, (int3) { door.x, zox_tst_hg_ground + 1, door.y });
    zox_log("[tst] home_ground: base [%i], floor [%i] outside ground [%i], door bottom [%i], expected block [%i]",
        home.floor, floor, ground, door_bottom, zox_tst_hg_ground);
    zox_tst_check(home.floor == zox_tst_hg_ground - 1, "the home's base is [%i], expected ground less one", home.floor);
    zox_tst_check(floor > 0, "the home has no floor block at ground level");
    zox_tst_check(ground > 0, "the ground beside the door is below the floor");
    zox_tst_check(door_bottom > 0, "the door has no bottom block one block above its ground");
    if (zox_tst_hg_visual) {
        zox_tst_check(!zox_lighting, "the view's --nolights argument left Lighting enabled");
        const entity vode = zox_tst_hg_door_vode(world);
        zox_tst_check(zox_valid(vode), "the doorway has no block vox to capture");
        if (zox_valid(vode)) {
            const entity model = zox_get_link(world, vode, ModelLink);
            const entity mesh = get_owner_lod_mesh(world, vode, zox_getv(vode, RenderDepth));
            const float3 position = zox_getv(vode, Position3D);
            const byte3 local = zox_getv(vode, VoxelLocalPosition);
            const entity parent = zox_get_parent(world, vode);
            const float3 parent_position = zox_getv(parent, Position3D);
            const float scale = zox_getv(zox_tst_hg_terrain, BlockScale);
            const float4 rotation = zox_getv(vode, Rotation3D);
            float3 expected = float3_add((float3) { door.x * scale, (home.floor + 2) * scale, door.y * scale },
                float3_single(0.5f * scale));
            expected = float3_add(expected, float4_rotate_float3(rotation, float3_single(0.5f * scale)));
            zox_tst_check(float3_distance(position, expected) < 0.001f,
                "the door vox is at [%.2f %.2f %.2f], not its doorway [%.2f %.2f %.2f]",
                position.x, position.y, position.z, expected.x, expected.y, expected.z);
            zox_log("[tst] home_ground door cell [%i %i %i], home [%i %i] facing [%i], local [%i %i %i]",
                door.x, home.floor + 2, door.y, home.center.x, home.center.y, home.facing, local.x, local.y, local.z);
            zox_log("[tst] home_ground door vox at [%.2f %.2f %.2f], parent [%s] at [%.2f %.2f %.2f], independent [%i]",
                position.x, position.y, position.z, zox_getn(parent),
                parent_position.x, parent_position.y, parent_position.z, zox_has(vode, DisableParentTransform));
            const entity instance = zox_get_link(world, vode, InstanceLink);
            const float4x4 matrix = zox_getv(vode, TransformMatrix);
            const color source = zox_getv(model, Color);
            const color_rgb palette = zox_has(model, ColorRGBs) && zox_get(model, ColorRGBs)->length ?
                zox_get(model, ColorRGBs)->value[0] : color_rgb_black;
            const float3 camera_position = zox_getv(zox_tst_hg_camera, Position3D);
            zox_log("[tst] home_ground camera [%.2f %.2f %.2f], door source [%i %i %i], palette [%i %i %i]",
                camera_position.x, camera_position.y, camera_position.z, source.r, source.g, source.b,
                palette.r, palette.g, palette.b);
            zox_log("[tst] home_ground door model [%i], mesh [%i], instance [%i], invisible [%i], matrix [%.2f %.2f %.2f], drawn [%i]",
                zox_valid(model), zox_valid(mesh), zox_valid(instance), zox_getv(vode, Invisible),
                matrix.w.x, matrix.w.y, matrix.w.z,
                zox_valid(mesh) && zox_has(mesh, MeshRenderCount) ? zox_getv(mesh, MeshRenderCount) : 0);
        }
        int2 size;
        byte* pixels = zox_tst_load_ppm(zox_tst_path("home_ground.ppm"), &size);
        zox_tst_check(pixels != NULL, "the home's front-view screenshot wasn't saved");
        free(pixels);
    }
}

void zox_tsts_home_ground(ecs* world) {
    (void) world;
    zox_tst_add("home_ground", zox_tst_home_ground_ready, zox_tst_home_ground_check, 60);
    zox_tst_set_setup("home_ground", zox_tst_home_ground_setup, 1);
    zox_tst_set_app("home_ground");
    zox_tst_add("home_ground_view", zox_tst_home_ground_ready, zox_tst_home_ground_check, 60);
    zox_tst_set_setup("home_ground_view", zox_tst_home_ground_view_setup, 1);
    zox_tst_set_game("home_ground_view");
}
