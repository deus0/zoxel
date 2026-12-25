// manual test: rock_shape, a rock from a seed (models/poly/fun/rock.c)
//  - 30 seeds in three boxes: each fills its box to its sides and never past them, is closed (every edge shared by two faces,
//    the other way round) and faces out (its volume's over 0, less than its box's)
//  - the same seed is the same rock, another isn't
//  - run: bash bsh/tst.sh rock_shape
static byte zox_tst_rock_ready(ecs* world) {
    (void) world;
    return 1;
}

static int zox_tst_rock_open(const rock_shape* rock) {
    int open = 0;
    signed char edges[rock_points][rock_points] = { { 0 } };
    for (int i = 0; i < rock_faces; i++) {
        const byte f[4] = { rock->faces[i].x, rock->faces[i].y, rock->faces[i].z, rock->faces[i].x };
        for (int k = 0; k < 3; k++) {
            edges[f[k]][f[k + 1]]++;
        }
    }
    for (int a = 0; a < rock_points; a++) {
        for (int b = 0; b < rock_points; b++) {
            open += edges[a][b] != edges[b][a] || edges[a][b] > 1;
        }
    }
    return open;
}

static void zox_tst_rock_check(ecs* world) {
    (void) world;
    const float3 halves[3] = { { 0.05f, 0.04f, 0.05f }, { 0.2f, 0.15f, 0.18f }, { 0.5f, 0.4f, 0.6f } };
    for (uint seed = 0; seed < 30; seed++) {
        const float3 half = halves[seed % 3];
        rock_shape rock, again, other;
        rock_generate(&rock, seed, half);
        rock_generate(&again, seed, half);
        rock_generate(&other, seed + 1, half);
        float3 most = float3_zero;
        for (int i = 0; i < rock_points; i++) {
            const float3 p = rock.points[i];
            most = float3_max(most, (float3) { fabsf(p.x), fabsf(p.y), fabsf(p.z) });
        }
        zox_tst_check(float3_distance(most, half) < 1e-4f, "rock [%i] is [%f %f %f] half its size, its box [%f %f %f]", seed, most.x, most.y, most.z, half.x, half.y, half.z);
        float volume = 0;
        for (int i = 0; i < rock_faces; i++) {
            volume += float3_dot(rock.points[rock.faces[i].x], float3_cross(rock.points[rock.faces[i].y], rock.points[rock.faces[i].z])) / 6;
        }
        const float share = volume / (8 * half.x * half.y * half.z);
        zox_tst_check(share > 0.2f && share < 0.9f, "rock [%i] fills [%f] of its box", seed, share);
        zox_tst_check(!zox_tst_rock_open(&rock), "rock [%i] has [%i] open edges", seed, zox_tst_rock_open(&rock));
        zox_tst_check(!memcmp(rock.points, again.points, sizeof(rock.points)), "rock [%i] isn't the same twice", seed);
        zox_tst_check(memcmp(rock.points, other.points, sizeof(rock.points)), "rocks [%i] and the next are the same", seed);
    }
}

static void zox_tsts_poly_models(void) {
    zox_tst_add("rock_shape", zox_tst_rock_ready, zox_tst_rock_check, 10);
    zox_tst_set_manual("rock_shape");
    zox_tst_set_setup("rock_shape", NULL, 1);
}
