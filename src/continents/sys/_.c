#include "plates.c"
#include "land.c"

void zox_systems_continents(ecs* world) {
    zox_system_1(
        continent_plates_system,
        zoxp_spawn,
        [in] continents.ContinentPosition,
        [out] core.GenerateCounter,
        [none] continents.Continent,
        [none] continents.GeneratePlates
    );
    zox_on_add(continent_plates_generate_event, [out] core.GenerateCounter, [none] continents.Continent, [none] core.Generating);
    zox_system(
        continent_land_system,
        zoxp_update,
        [in] continents.ContinentPosition,
        [out] core.GenerateCounter,
        [out] continents.LandMap,
        [out] continents.UpliftMap,
        [out] continents.TemperatureMap,
        [out] continents.HumidityMap,
        [none] continents.Continent,
        [none] continents.GenerateLand
    );
    zox_on_add(continent_land_generate_event, [out] core.GenerateCounter, [none] continents.Continent, [none] core.Generating);
}
