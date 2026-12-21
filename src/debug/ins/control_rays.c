// the control pipe's game rays (control.c): what each ray's on (target), and the nearest blocks or characters by name or
//  kind (near), their way as the head's yaw and pitch to turn to them (head yaw pitch); replies as lines into out
#define control_near_max 64
#define control_near_shown 5
#define control_near_radius 8

typedef struct {
    float distance;
    float3 at;
    entity e;           // a character's (it moves), 0 a block's
    char label[80];
} control_found;

// a line added to a reply
static void control_line(char* out, size_t size, const char* line) {
    const size_t length = strlen(out);
    snprintf(out + length, size > length ? size - length : 0, "%s%s", length ? "\n" : "", line);
}

// a character's kind: a quest giver, villager, slime, monster, critter, player
static const char* control_character_kind(ecs* world, entity e) {
    if (zox_valid(zox_get_link(world, e, PlayerLink))) {
        return "player";
    }
    return zox_has(e, QuestGiver) ? "quest giver" : zox_has(e, Villager) ? "villager" : zox_has(e, CharacterSlime) ? "slime" :
        zox_has(e, Monster) ? "monster" : zox_has(e, Critter) ? "critter" : "character";
}

// a block's name (its ZoxName), "" if none
static const char* control_block_name(ecs* world, entity block) {
    return zox_valid(block) && zox_has(block, ZoxName) ? zox_get(block, ZoxName)->value : "";
}

// a word in a name, its case ignored
static byte control_name_has(const char* name, const char* word) {
    const size_t length = strlen(word);
    for (const char* p = name; length && *p; p++) {
        size_t i = 0;
        while (i < length && p[i] && tolower((unsigned char) p[i]) == tolower((unsigned char) word[i])) {
            i++;
        }
        if (i == length) {
            return 1;
        }
    }
    return 0;
}

// what a ray's on: a block (its name, a sized one's base), a character (its name and kind), or nothing
static void control_ray_reply(ecs* world, const char* by, entity caster, char* out, size_t size) {
    char text[200];
    const RaycastVoxelData* ray = zox_valid(caster) && zox_has(caster, RaycastVoxelData) ? zox_get(caster, RaycastVoxelData) : NULL;
    if (!ray || !zox_valid(ray->chunk) || (ray->result != rayhit_terrain && ray->result != rayhit_block_vox &&
        ray->result != rayhit_character)) {
        snprintf(text, sizeof(text), "%s on nothing", by);
    } else if (ray->result == rayhit_character) {
        snprintf(text, sizeof(text), "%s on %s [%s] at %.2f", by, zox_get_name(ray->chunk),
            control_character_kind(world, ray->chunk), ray->distance);
    } else {
        const entity terrain = zox_get_parent(world, ray->chunk);
        int3 base;
        const entity block = multi_block_base_at(world, terrain, zox_get_parent(world, terrain),
            chunk_block_position(world, ray->chunk, ray->positionl), &base);
        snprintf(text, sizeof(text), "%s on %s [%i %i %i] at %.2f", by, control_block_name(world, block), base.x, base.y, base.z,
            ray->distance);
    }
    control_line(out, size, text);
}

// each hand's game ray, and the head's while it's cast (no hand tracked: not RaycastHanded)
static void control_rays_reply(ecs* world, entity player, char* out, size_t size) {
    control_ray_reply(world, "left ray", xr_controllers[xr_hand_left], out, size);
    control_ray_reply(world, "right ray", xr_controllers[xr_hand_right], out, size);
    const entity character = zox_valid(player) ? zox_get_link(world, player, CharacterLink) : 0;
    if (zox_valid(character) && !zox_has(character, RaycastHanded)) {
        control_ray_reply(world, "head ray", character, out, size);
    }
}

// a way from the eyes as the head's yaw and pitch (degrees, the head's room: head yaw pitch), else the view's turn to it
static float2 control_view_angles(ecs* world, entity camera, entity character, float3 way) {
    if (zox_xr_active && zox_valid(character)) {
        const entity body = character;
        way = float4_rotate_float3(quaternion_inverse(xr_body_rotation(world, body)), way);
    } else if (zox_has(camera, RaycastNormal)) {
        const float3 view = zox_getv(camera, RaycastNormal);
        const float turn = atan2f(-way.x, -way.z) - atan2f(-view.x, -view.z);
        return (float2) { remainderf(turn, 2 * (float) M_PI) * 180 / (float) M_PI, asinf(way.y) * 180 / (float) M_PI };
    }
    return (float2) { atan2f(-way.x, -way.z) * 180 / (float) M_PI, asinf(way.y) * 180 / (float) M_PI };
}

// a way's heading (degrees): in a headset the room's turn (head yaw pitch, as the tracking space), else the world's
static float control_heading(float3 way) {
    if (zox_xr_active) {
        way = float4x4_multiply_float3_without_translation(float4x4_inverse(xr_view_body_get()), way);
    }
    return atan2f(-way.x, -way.z) * 180 / (float) M_PI;
}

static void control_near_add(control_found* found, int* count, float3 eyes, float3 at, entity e, const char* label) {
    if (*count < control_near_max) {
        found[*count].distance = float3_distance(eyes, at);
        found[*count].at = at;
        found[*count].e = e;
        snprintf(found[*count].label, sizeof(found[*count].label), "%s", label);
        (*count)++;
    }
}

// the blocks round the eyes named so (a sized one by its base), at their middles
static void control_near_blocks(ecs* world, entity terrain, float3 eyes, const char* word, int radius, control_found* found, int* count) {
    const entity realm = zox_get_parent(world, terrain);
    const float scale = zox_getv(terrain, BlockScale);
    const int3 middle = real_position_to_block_position(eyes, scale);
    signed char matches[256];
    memset(matches, -1, sizeof(matches));
    for (int x = -radius; x <= radius; x++)
    for (int y = -radius; y <= radius; y++)
    for (int z = -radius; z <= radius; z++) {
        const int3 p = int3_add(middle, (int3) { x, y, z });
        const int voxel = terrain_voxel_at(world, terrain, p);
        if (voxel <= 0 || voxel > 255) {
            continue;
        }
        if (matches[voxel] < 0) {
            const entity block = realm_voxel_block(world, realm, voxel);
            matches[voxel] = !zox_has(block, BlockFiller) && control_name_has(control_block_name(world, block), word);
        }
        if (matches[voxel]) {
            char label[80];
            snprintf(label, sizeof(label), "%s [%i %i %i]", control_block_name(world, realm_voxel_block(world, realm, voxel)), p.x, p.y, p.z);
            control_near_add(found, count, eyes, float3_scale(float3_add(int3_to_float3(p), float3_single(0.5f)), scale), 0, label);
        }
    }
}

// the characters within reach named so or of that kind, not the player's
static void control_near_characters(ecs* world, entity player, float3 eyes, const char* word, float reach, control_found* found, int* count) {
    const entity own = zox_get_link(world, player, CharacterLink);
    zox_each_begin(Character);
        if (e == own || !zox_has(e, Position3D) || zox_has(e, Dead)) {
            continue;
        }
        const char* kind = control_character_kind(world, e);
        const float3 at = zox_getv(e, Position3D);
        // a quest giver's a villager too
        const byte named = control_name_has(kind, word) || (zox_has(e, Villager) && control_name_has("villager", word)) ||
            control_name_has(zox_get_name(e), word) ||
            (zox_has(e, ZoxName) && control_name_has(zox_get(e, ZoxName)->value, word)) || strtoull(word, NULL, 10) == e;
        if (float3_distance(eyes, at) <= reach && named) {
            char label[80];
            snprintf(label, sizeof(label), "%s [%s]", zox_get_name(e), kind);
            control_near_add(found, count, eyes, at, e, label);
        }
    zox_each_end();
}

// the places within reach: "town" a town's middle, "house" or "home" a home's (at the eyes' height: goto walks flat)
static void control_near_places(ecs* world, float3 eyes, const char* word, float reach, float scale, control_found* found, int* count) {
    const byte town = !strcmp(word, "town"), home = !strcmp(word, "house") || !strcmp(word, "home");
    if (!town && !home) {
        return;
    }
    zox_each_begin(BlockPosition2);
        if (town ? !zox_has(e, Town) : !zox_has(e, Home)) {
            continue;
        }
        const int2 p = zox_getv(e, BlockPosition2);
        const float3 at = { (p.x + 0.5f) * scale, eyes.y, (p.y + 0.5f) * scale };
        if (float3_distance(eyes, at) <= reach) {
            char label[80];
            snprintf(label, sizeof(label), "%s [%i %i]", town ? "town" : "home", p.x, p.y);
            control_near_add(found, count, eyes, at, 0, label);
        }
    zox_each_end();
}

static int control_found_closer(const void* a, const void* b) {
    const float d = ((const control_found*) a)->distance - ((const control_found*) b)->distance;
    return d < 0 ? -1 : d > 0;
}

// the closest blocks and characters named so or of that kind (a word, or a name and a radius in blocks), from the eyes;
//  -1 with nothing to look from
static int control_find(ecs* world, entity player, const char* rest, control_found* found, float3* eyes, char* word, int* radius) {
    snprintf(word, 32, "%s", rest);
    *radius = control_near_radius;
    char* last = strrchr(word, ' ');
    if (last && last[1] >= '0' && last[1] <= '9') {
        *radius = atoi(last + 1);
        *last = 0;
    }
    for (int i = (int) strlen(word) - 1; i >= 0 && word[i] == ' '; i--) {
        word[i] = 0;
    }
    const entity camera = zox_valid(player) ? zox_get_link(world, player, CameraLink) : 0;
    if (!word[0] || !zox_valid(camera) || !zox_valid(local_terrain)) {
        return -1;
    }
    *radius = int_max(1, int_min(*radius, 64));
    *eyes = zox_getv(camera, Position3D);
    int count = 0;
    control_near_blocks(world, local_terrain, *eyes, word, *radius, found, &count);
    control_near_characters(world, player, *eyes, word, *radius * zox_getv(local_terrain, BlockScale), found, &count);
    control_near_places(world, *eyes, word, *radius * zox_getv(local_terrain, BlockScale), zox_getv(local_terrain, BlockScale), found, &count);
    qsort(found, count, sizeof(*found), control_found_closer);
    return count;
}

// near <name, kind or number> [radius in blocks]: the closest blocks and characters, each's yaw (from the body's facing)
//  and heading (the room's, head yaw pitch), its pitch, its distance
static void control_near(ecs* world, entity player, const char* rest, char* out, size_t size) {
    char word[32], text[200];
    int radius;
    float3 eyes;
    control_found found[control_near_max];
    const int count = control_find(world, player, rest, found, &eyes, word, &radius);
    if (count < 0) {
        control_line(out, size, "near <block, kind or name> [radius]: nothing to look from");
        return;
    }
    const entity camera = zox_get_link(world, player, CameraLink);
    for (int i = 0; i < count && i < control_near_shown; i++) {
        const float3 way = float3_normalize(float3_sub(found[i].at, eyes));
        const float2 angles = control_view_angles(world, camera, zox_get_link(world, player, CharacterLink), way);
        snprintf(text, sizeof(text), "near %s yaw %.1f heading %.1f pitch %.1f at %.2f", found[i].label, angles.x,
            control_heading(way), angles.y, found[i].distance);
        control_line(out, size, text);
    }
    if (!count) {
        snprintf(text, sizeof(text), "near %s: none within %i blocks", word, radius);
        control_line(out, size, text);
    }
}
