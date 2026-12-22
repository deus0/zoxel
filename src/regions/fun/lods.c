// A region's SimulationLod by its distance in regions from the closest streamer: 0 its own and those next to it, then
//  one coarser each time the distance doubles (2, 4, 8 ..)
static inline byte region_simulation_lod(int distance) {
    byte lod = 0;
    for (; distance > 1; distance /= 2) {
        lod++;
    }
    return lod;
}
