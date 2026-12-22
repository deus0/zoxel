// A continent's plates, from the world's seed and its position alone: so one can plan its neighbours' too without them there,
//  and the land runs on over the line between two (fun/land.c)
//  - spread out, each of a few spots the furthest from those there. How many are land is its own share, from nearly none
//      (a sea with islands) to nearly all
//  - the world's middle is on land, a new game starts there: continent 0's first plate
#define continent_plate_spots 6
#define continent_plate_land_min 10     // percent
#define continent_plate_land_max 90

typedef struct {
    float2 position;    // in the continent's cells
    float2 drift;
    byte height;
} ContinentPlate;

static byte continent_plates_plan(lint world_seed, int2 position, ContinentPlate* plates) {
    uint rng = seed_stream(position_seed2((uint) world_seed, position), 1);
    const byte count = seed_next_range(&rng, continent_plates_min, continent_plates_max + 1);
    const byte land_chance = seed_next_range(&rng, continent_plate_land_min, continent_plate_land_max + 1);
    const byte starts = int2_equals(position, int2_zero);
    for (byte i = 0; i < count; i++) {
        ContinentPlate* plate = &plates[i];
        float best = -1;
        for (byte spot = 0; spot < continent_plate_spots; spot++) {
            const float2 at = { continent_dividor * seed_next_range(&rng, 0, 1000) / 1000.0f,
                continent_dividor * seed_next_range(&rng, 0, 1000) / 1000.0f };
            float nearest = continent_dividor * 2;
            for (byte j = 0; j < i; j++) {
                nearest = float_min(nearest, float2_distance(at, plates[j].position));
            }
            if (nearest > best) {
                best = nearest;
                plate->position = at;
            }
        }
        if (starts && !i) {
            plate->position = (float2) { continent_dividor / 2.0f, continent_dividor / 2.0f };
        }
        const byte land = seed_next_chance(&rng, land_chance) || (starts && !i);
        plate->height = land ? seed_next_range(&rng, 116, 168) : seed_next_range(&rng, 24, 72);
        const float way = seed_next_range(&rng, 0, 360) * degreesToRadians;
        const float speed = seed_next_range(&rng, 20, 101) / 100.0f;
        plate->drift = (float2) { cosf(way) * speed, sinf(way) * speed };
    }
    return count;
}

// the plates that reach a continent's cells: its own first, then those of the 8 round it, all in its cells
#define continent_plates_near (continent_plates_max * 9)
static byte continent_plates_round(lint world_seed, int2 position, ContinentPlate* plates) {
    byte count = continent_plates_plan(world_seed, position, plates);
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
        if (!x && !y) {
            continue;
        }
        const byte first = count;
        count += continent_plates_plan(world_seed, (int2) { position.x + x, position.y + y }, plates + first);
        for (byte i = first; i < count; i++) {
            plates[i].position.x += x * continent_dividor;
            plates[i].position.y += y * continent_dividor;
        }
    }
    return count;
}
