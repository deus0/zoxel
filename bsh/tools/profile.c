// sums up a profile's raw data (the engine's src/_/profile/fun/export.c: frames.csv, systems.csv, names.csv in a
//  folder): the frames (fps, median, 1% low, the gpu's time), the systems by average, the slowest frames whole
//  (each system's start, length, threads' time, runs and rows: a timeline, then its slowest observers from
//  observers.csv when there). Built and run by profile_summary.sh
//  usage: profile <folder> [slowest frames shown, 10]
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int frame; double wall, systems, merges, observers, gpu; long commands, adds, removes, sets, deletes, tables;
    double cpu, memory; long entities, draws, indices;
    double wait; char where[32];    // the cpu's waits on the gpu, its longest's place (newer files: else 0, "-")
    double outside, gap; char gap_after[64];
    double flecs, rematch; long syncs;        // flecs' own frame time (its progress whole), sync points, rematching  // before its first system and after its last; its largest gap between
                                              //  systems and the one before it (newer files: else 0, "-")
} Frame;
typedef struct { int frame, system; unsigned long begin, end; double ms, cpu; double runs, rows; double draws, indices; } Row;
typedef struct { double sum, worst, cpu, draws, indices; int frames; } Total;

static char names[4096][96];
static int multi[4096];
static int names_count = 0;
static Frame* frames = NULL;
static int frames_count = 0;
static Row* rows = NULL;
static long rows_count = 0;

static FILE* open_csv(const char* folder, const char* name) {
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s", folder, name);
    FILE* file = fopen(path, "r");
    if (!file) {
        fprintf(stderr, "no %s\n", path);
        exit(1);
    }
    char header[512];
    if (!fgets(header, sizeof(header), file)) {
        fprintf(stderr, "%s is empty\n", path);
        exit(1);
    }
    return file;
}

typedef struct { int frame; char name[96]; double ms; long calls; } ObserverRow;
static ObserverRow* observer_rows = NULL;
static long observer_rows_count = 0;

// observers.csv (newer profiles only): each observer's time a frame
static void load_observers(const char* folder) {
    char path[1024];
    snprintf(path, sizeof(path), "%s/observers.csv", folder);
    FILE* file = fopen(path, "r");
    if (!file) {
        return;
    }
    char line[256];
    long capacity = 0;
    if (!fgets(line, sizeof(line), file)) {
        fclose(file);
        return;
    }
    while (fgets(line, sizeof(line), file)) {
        ObserverRow r;
        if (sscanf(line, "%d,%95[^,],%lf,%ld", &r.frame, r.name, &r.ms, &r.calls) != 4) {
            continue;
        }
        if (observer_rows_count == capacity) {
            capacity = capacity ? capacity * 2 : 4096;
            observer_rows = realloc(observer_rows, capacity * sizeof(ObserverRow));
        }
        observer_rows[observer_rows_count++] = r;
    }
    fclose(file);
}

static int compare_observer_slowest(const void* a, const void* b) {
    const double x = ((const ObserverRow*) a)->ms, y = ((const ObserverRow*) b)->ms;
    return x < y ? 1 : x > y ? -1 : 0;
}

static const char* name_of(int id) {
    return id >= 0 && id < names_count && names[id][0] ? names[id] : "?";
}

static int compare_double(const void* a, const void* b) {
    const double x = *(const double*) a, y = *(const double*) b;
    return x < y ? -1 : x > y;
}

static int compare_frame_slowest(const void* a, const void* b) {
    const double x = frames[*(const int*) a].wall, y = frames[*(const int*) b].wall;
    return x < y ? 1 : x > y ? -1 : 0;
}

static Total* totals_sorted;
static int compare_total(const void* a, const void* b) {
    const double x = totals_sorted[*(const int*) a].sum, y = totals_sorted[*(const int*) b].sum;
    return x < y ? 1 : x > y ? -1 : 0;
}

static int compare_row_start(const void* a, const void* b) {
    const Row* x = a;
    const Row* y = b;
    // unspanned (begin 0) last, by their time
    if (!x->begin != !y->begin) {
        return !x->begin ? 1 : -1;
    }
    if (!x->begin) {
        return x->ms < y->ms ? 1 : x->ms > y->ms ? -1 : 0;
    }
    return x->begin < y->begin ? -1 : x->begin > y->begin;
}

// the value at a fraction of sorted values (0.5 the median, 0.99 the 1% low)
static double at(const double* sorted, int count, double fraction) {
    return count ? sorted[(int) (fraction * (count - 1))] : 0;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <profile folder> [slowest frames shown]\n", argv[0]);
        return 2;
    }
    const char* folder = argv[1];
    const int shown = argc > 2 ? atoi(argv[2]) : 10;
    char line[1024];
    FILE* file = open_csv(folder, "names.csv");
    while (fgets(line, sizeof(line), file)) {
        int id, mt;
        char name[96];
        if (sscanf(line, "%d,%95[^,],%d", &id, name, &mt) == 3 && id >= 0 && id < 4096) {
            snprintf(names[id], sizeof(names[id]), "%s", name);
            multi[id] = mt;
            names_count = id + 1 > names_count ? id + 1 : names_count;
        }
    }
    fclose(file);
    file = open_csv(folder, "frames.csv");
    int capacity = 0;
    while (fgets(line, sizeof(line), file)) {
        Frame f;
        f.wait = f.outside = f.gap = f.flecs = f.rematch = 0;
        f.syncs = 0;
        snprintf(f.where, sizeof(f.where), "-");
        snprintf(f.gap_after, sizeof(f.gap_after), "-");
        if (sscanf(line, "%d,%lf,%lf,%lf,%lf,%lf,%ld,%ld,%ld,%ld,%ld,%ld,%lf,%lf,%ld,%ld,%ld,%lf,%31[^,\n],%lf,%lf,%63[^,],%lf,%ld,%lf",
            &f.frame, &f.wall, &f.systems, &f.merges, &f.observers, &f.gpu, &f.commands, &f.adds, &f.removes, &f.sets,
            &f.deletes, &f.tables, &f.cpu, &f.memory, &f.entities, &f.draws, &f.indices, &f.wait, f.where, &f.outside, &f.gap,
            f.gap_after, &f.flecs, &f.syncs, &f.rematch) < 17) {
            continue;
        }
        if (frames_count == capacity) {
            capacity = capacity ? capacity * 2 : 4096;
            frames = realloc(frames, capacity * sizeof(Frame));
        }
        frames[frames_count++] = f;
    }
    fclose(file);
    // flecs adds a frame's time as the next one begins: a row's flecs_ms, syncs and rematch are the frame before's
    for (int i = 0; i + 1 < frames_count; i++) {
        frames[i].flecs = frames[i + 1].flecs;
        frames[i].syncs = frames[i + 1].syncs;
        frames[i].rematch = frames[i + 1].rematch;
    }
    file = open_csv(folder, "systems.csv");
    long rows_capacity = 0;
    while (fgets(line, sizeof(line), file)) {
        Row r;
        // draws and indices: newer files (an older one's 0)
        r.draws = r.indices = 0;
        if (sscanf(line, "%d,%d,%lu,%lu,%lf,%lf,%lf,%lf,%lf,%lf", &r.frame, &r.system, &r.begin, &r.end, &r.ms, &r.cpu,
            &r.runs, &r.rows, &r.draws, &r.indices) < 8) {
            continue;
        }
        if (rows_count == rows_capacity) {
            rows_capacity = rows_capacity ? rows_capacity * 2 : 65536;
            rows = realloc(rows, rows_capacity * sizeof(Row));
        }
        rows[rows_count++] = r;
    }
    fclose(file);
    if (!frames_count) {
        fprintf(stderr, "no frames in %s\n", folder);
        return 1;
    }
    // the frames: fps, median, lows; the gpu's
    double* walls = malloc(frames_count * sizeof(double));
    double* gpus = malloc(frames_count * sizeof(double));
    double wall_sum = 0, systems_sum = 0, merges_sum = 0, gpu_sum = 0, cpu_sum = 0, draws_sum = 0, indices_sum = 0;
    double memory_min = frames[0].memory, memory_max = frames[0].memory;
    long entities_max = 0;
    int gpu_count = 0;
    for (int i = 0; i < frames_count; i++) {
        walls[i] = frames[i].wall;
        wall_sum += frames[i].wall;
        systems_sum += frames[i].systems;
        merges_sum += frames[i].merges;
        cpu_sum += frames[i].cpu;
        draws_sum += frames[i].draws;
        indices_sum += frames[i].indices;
        memory_min = frames[i].memory < memory_min ? frames[i].memory : memory_min;
        memory_max = frames[i].memory > memory_max ? frames[i].memory : memory_max;
        entities_max = frames[i].entities > entities_max ? frames[i].entities : entities_max;
        if (frames[i].gpu > 0) {
            gpus[gpu_count++] = frames[i].gpu;
            gpu_sum += frames[i].gpu;
        }
    }
    qsort(walls, frames_count, sizeof(double), compare_double);
    qsort(gpus, gpu_count, sizeof(double), compare_double);
    const double mean = wall_sum / frames_count;
    // the lowest low first: the one hitch a player feels (a 1% low averages it away)
    printf("%s: [%i] frames, [%.1f] fps (a frame [%.2fms]), lowest low [%.0f fps] (its frame [%.1fms]), median [%.2fms],"
        " 1%% low [%.0f fps]\n", folder, frames_count, 1000 / mean, mean, 1000 / walls[frames_count - 1],
        walls[frames_count - 1], at(walls, frames_count, 0.5), 1000 / at(walls, frames_count, 0.99));
    printf("  an average frame: systems [%.2fms] merges [%.2fms] the rest [%.2fms] (rendering's submit, the wait for the gpu)\n",
        systems_sum / frames_count, merges_sum / frames_count, mean - systems_sum / frames_count - merges_sum / frames_count);
    printf("  the cpu: [%.2fms] a frame over every thread, [%.1f] cores busy on average; memory [%.0f] to [%.0f] MB (first [%.0f], last [%.0f]);"
        " entities up to [%ld]\n", cpu_sum / frames_count, cpu_sum / wall_sum, memory_min, memory_max, frames[0].memory,
        frames[frames_count - 1].memory, entities_max);
    printf("  draws [%.0f] a frame, indices [%.0fk] a frame (triangles [%.0fk])\n", draws_sum / frames_count,
        indices_sum / frames_count / 1000, indices_sum / frames_count / 3000);
    if (gpu_count) {
        printf("  the gpu: [%.2fms] a frame, median [%.2fms], 1%% high [%.2fms], slowest [%.1fms] (%s bound: the gpu %s the cpu's frame)\n",
            gpu_sum / gpu_count, at(gpus, gpu_count, 0.5), at(gpus, gpu_count, 0.99), gpus[gpu_count - 1],
            gpu_sum / gpu_count > 0.8 * mean ? "gpu" : "cpu", gpu_sum / gpu_count > 0.8 * mean ? "near" : "under");
    } else {
        printf("  the gpu: not timed (no timestamps: opengl, or the queue can't)\n");
    }
    // the systems by average
    Total* totals = calloc(names_count > 0 ? names_count : 1, sizeof(Total));
    for (long i = 0; i < rows_count; i++) {
        const Row* r = &rows[i];
        if (r->system < 0 || r->system >= names_count) {
            continue;
        }
        totals[r->system].sum += r->ms;
        totals[r->system].cpu += r->cpu;
        totals[r->system].frames++;
        totals[r->system].draws += r->draws;
        totals[r->system].indices += r->indices;
        if (r->ms > totals[r->system].worst) {
            totals[r->system].worst = r->ms;
        }
    }
    int* order = malloc((names_count > 0 ? names_count : 1) * sizeof(int));
    for (int i = 0; i < names_count; i++) {
        order[i] = i;
    }
    totals_sorted = totals;
    qsort(order, names_count, sizeof(int), compare_total);
    printf("  systems, ms a frame (of every frame), its slowest frame's, cpu a frame (every thread's), frames it ran:\n");
    for (int i = 0; i < 25 && i < names_count && totals[order[i]].sum > 0; i++) {
        const Total* t = &totals[order[i]];
        printf("    %7.3f  %7.2f  %7.3f  %6i  %s%s\n", t->sum / frames_count, t->worst, t->cpu / frames_count, t->frames,
            name_of(order[i]), multi[order[i]] ? " (mt)" : "");
    }
    // the systems that draw, by indices: what the gpu's time goes on
    int* drawers = malloc((names_count > 0 ? names_count : 1) * sizeof(int));
    int drawers_count = 0;
    for (int i = 0; i < names_count; i++) {
        if (totals[i].indices > 0) {
            drawers[drawers_count++] = i;
        }
    }
    for (int i = 1; i < drawers_count; i++) {
        for (int j = i; j > 0 && totals[drawers[j]].indices > totals[drawers[j - 1]].indices; j--) {
            const int swap = drawers[j];
            drawers[j] = drawers[j - 1];
            drawers[j - 1] = swap;
        }
    }
    if (drawers_count) {
        printf("  drawing systems, a frame: indices (thousands, triangles a third), draws:\n");
        for (int i = 0; i < drawers_count && i < 15; i++) {
            const Total* t = &totals[drawers[i]];
            printf("    %9.1fk  %7.1f  %s\n", t->indices / frames_count / 1000.0, t->draws / frames_count, name_of(drawers[i]));
        }
    }
    free(drawers);
    load_observers(folder);
    ObserverRow* frame_observers = malloc((observer_rows_count > 0 ? observer_rows_count : 1) * sizeof(ObserverRow));
    // the slowest frames whole
    int* slowest = malloc(frames_count * sizeof(int));
    for (int i = 0; i < frames_count; i++) {
        slowest[i] = i;
    }
    qsort(slowest, frames_count, sizeof(int), compare_frame_slowest);
    Row* frame_rows = malloc((rows_count > 0 ? rows_count : 1) * sizeof(Row));
    for (int s = 0; s < shown && s < frames_count; s++) {
        const Frame* f = &frames[slowest[s]];
        printf("\nframe [%i], the %i%s slowest: [%.2fms], systems [%.2fms] merges [%.2fms] observers [%.2fms] gpu [%.2fms]"
            " (a frame or so late); commands [%ld]: add [%ld] remove [%ld] set [%ld] delete [%ld], tables made [%ld]\n"
            "  cpu [%.2fms] every thread, memory [%.0fMB], entities [%ld], draws [%ld], indices [%ld], waited on the gpu"
            " [%.2fms] (longest at [%s])\n"
            "  no system running: before the first and after the last [%.2fms], the largest gap between [%.2fms] (after [%s])\n"
            "  flecs' frame [%.2fms] (outside it [%.2fms]), syncs [%ld], rematch [%.2fms]\n",
            f->frame, s + 1, s == 0 ? "st" : s == 1 ? "nd" : s == 2 ? "rd" : "th", f->wall, f->systems, f->merges,
            f->observers, f->gpu, f->commands, f->adds, f->removes, f->sets, f->deletes, f->tables, f->cpu, f->memory,
            f->entities, f->draws, f->indices, f->wait, f->where, f->outside, f->gap, f->gap_after,
            f->flecs, f->flecs > 0 ? f->wall - f->flecs : 0, f->syncs, f->rematch);
        int count = 0;
        unsigned long first = 0;
        for (long i = 0; i < rows_count; i++) {
            if (rows[i].frame == f->frame) {
                frame_rows[count++] = rows[i];
                if (rows[i].begin && (!first || rows[i].begin < first)) {
                    first = rows[i].begin;
                }
            }
        }
        qsort(frame_rows, count, sizeof(Row), compare_row_start);
        printf("    start ms  length ms     ms  cpu ms  runs   rows  system (start from its first; unspanned: flecs' time, last)\n");
        for (int i = 0; i < count; i++) {
            const Row* r = &frame_rows[i];
            if (r->begin) {
                printf("    %8.3f  %8.3f  %6.3f  %6.3f  %4.0f  %5.0f  %s%s\n", (r->begin - first) / 1000.0,
                    (r->end - r->begin) / 1000.0, r->ms, r->cpu, r->runs, r->rows, name_of(r->system), multi[r->system] ? " (mt)" : "");
            } else {
                printf("           -         -  %6.3f  %6.3f     -      -  %s (unspanned)\n", r->ms, r->cpu, name_of(r->system));
            }
        }
        int observers = 0;
        for (long i = 0; i < observer_rows_count; i++) {
            if (observer_rows[i].frame == f->frame) {
                frame_observers[observers++] = observer_rows[i];
            }
        }
        if (observers) {
            qsort(frame_observers, observers, sizeof(ObserverRow), compare_observer_slowest);
            printf("    observers, the slowest:   ms   calls\n");
            for (int i = 0; i < observers && i < 8; i++) {
                printf("    %24s %6.3f  %6ld\n", frame_observers[i].name, frame_observers[i].ms, frame_observers[i].calls);
            }
        }
    }
    return 0;
}
