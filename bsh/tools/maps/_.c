// The maps tool's reader: what a dump of the game's --maps left in a folder, summed up and drawn (bsh/tools/maps.sh)
//  - maps stats <folder>: the land as numbers, written there as stats.tsv too
//  - maps compare <before> <after> <out>: what changed between two dumps with their stats made
//  - maps sheet <out> <maps, by commas> <folder>..: many seeds' dumps on one picture
//  - maps slice <folder>: a line through the land from the side
//  - maps atlas <folder>: a --regions dump as one picture with everything on it
//  - maps roads <folder> [--roads] [--worst <n>] [--road <id>]
#include "dump.c"
#include "draw.c"
#include "roads.c"
#include "stats.c"
#include "compare.c"
#include "sheet.c"
#include "slice.c"
#include "atlas.c"

int main(int argc, char** argv) {
    const char* job = argc > 2 ? argv[1] : "";
    if (!strcmp(job, "stats")) return stats_main(argv[2]);
    if (!strcmp(job, "compare") && argc == 5) return compare_main(argv[2], argv[3], argv[4]);
    if (!strcmp(job, "sheet") && argc > 4) return sheet_main(argv[2], argv[3], (const char**) argv + 4, argc - 4);
    if (!strcmp(job, "slice")) return slice_main(argv[2]);
    if (!strcmp(job, "atlas")) return atlas_main(argv[2]);
    if (!strcmp(job, "roads")) return roads_main(argv[2], argc - 3, argv + 3);
    fprintf(stderr, "usage: maps <stats|compare|sheet|slice|roads|atlas> <folder> (bsh/tools/maps.sh)\n");
    return 2;
}
