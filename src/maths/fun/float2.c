static inline byte float2_equals(float2 a, float2 b) {
    return a.x == b.x && a.y == b.y;
}

static inline void float2_make_zero(float2* value) {
    value->x = 0;
    value->y = 0;
}

static inline float2 float2_multiply(float2 a, float2 b) {
    return (float2) { a.x * b.x, a.y * b.y };
}

static inline void float2_multiply_float_p(float2 *input, const float mul) {
    input->x *= mul;
    input->y *= mul;
}

static inline void float2_multiply_float2_p(float2 *input, const float2 mul) {
    input->x *= mul.x;
    input->y *= mul.y;
}

static inline void float2_divide_float2(float2 *v, const float2 d) {
    if (d.x != 0) v->x /= d.x;
    if (d.y != 0) v->y /= d.y;
}

static inline void float2_divide_p(float2 *v, const float d) {
    if (d != 0) {
        v->x /= d;
        v->y /= d;
    }
}

static inline void float2_add_float2_p(float2 *input, const float2 add) {
    input->x += add.x;
    input->y += add.y;
}

static inline float2 float2_multiply_float(const float2 input, const float mul) {
    return (float2) { input.x * mul, input.y * mul };
}

static inline float2 float2_divide1(float2 input, float div) {
    if (!div) {
        return input;
    } else {
        return (float2) { input.x / div, input.y / div };
    }
}

static inline float2 float2_divide(float2 input, float2 div) {
    if (!div.x) {
        div.x = 1;
    }
    if (!div.y) {
        div.y = 1;
    }
    return (float2) { input.x / div.x, input.y / div.y };
}

static inline float2 float2_sub(const float2 a, const float2 b) {
    return (float2) { a.x - b.x, a.y - b.y };
}

static inline float2 float2_add(const float2 a, const float2 b) {
    return (float2) { a.x + b.x, a.y + b.y };
}

static inline float float2_highest(const float2 input) {
    if (input.x > input.y) return input.x;
    else return input.y;
}

static inline float float2_lowest(const float2 input) {
    if (input.x < input.y) return input.x;
    else return input.y;
}

static inline void float2_normalize_p(float2 *input) {
    float length = sqrt(input->x * input->x + input->y * input->y);
    float2_divide_p(input, length);
}

static inline float2 float2_normalize(float2 input) {
    float length = sqrt(input.x * input.x + input.y * input.y);
    return float2_divide1(input, length);
}

static inline float2 normalize2D(float2 input) {
    float length = sqrt(input.x * input.x + input.y * input.y);
    if (!length) {
        return input;
    }
    return (float2) { input.x / length, input.y / length };
}


static inline float float2_distance(float2 a, float2 b) {
    return sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y));
}

static inline float2 float2_single(float v) {
    return (float2) { v, v };
}

static inline float2 float2_rotate(float2 v, float angle) {
    float s = sinf(angle);
    float c = cosf(angle);
    return (float2) {
        v.x * c - v.y * s,
        v.x * s + v.y * c
    };
}

static inline float float2_dot(const float2 a, const float2 b) {
    return a.x * b.x + a.y * b.y;
}

static inline float float2_length(const float2 a) {
    return sqrtf(a.x * a.x + a.y * a.y);
}

// the closest point to p on the line from a to b
static inline float2 float2_closest_on_line(const float2 p, const float2 a, const float2 b) {
    const float2 along = float2_sub(b, a);
    const float squared = float2_dot(along, along);
    const float t = squared > 0 ? fmaxf(0, fminf(1, float2_dot(float2_sub(p, a), along) / squared)) : 0;
    return float2_add(a, float2_multiply_float(along, t));
}

// in the triangle a b c, either way round, its edges too
static inline byte float2_in_triangle(const float2 p, const float2 a, const float2 b, const float2 c) {
    const float ab = (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);
    const float bc = (c.x - b.x) * (p.y - b.y) - (c.y - b.y) * (p.x - b.x);
    const float ca = (a.x - c.x) * (p.y - c.y) - (a.y - c.y) * (p.x - c.x);
    const float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    return fabsf(area) > 1e-9f && ((ab >= 0 && bc >= 0 && ca >= 0) || (ab <= 0 && bc <= 0 && ca <= 0));
}

// the closest point to p in the area a few points stretch over (their convex hull), each a disc of a radius; p itself
//  inside it, or with no points. For a handful: it tries every pair and triangle of them
static inline float2 float2_closest_in_hull(const float2 p, const float2* points, const byte count, const float radius) {
    if (!count) {
        return p;
    }
    float2 closest = points[0];
    float nearest = float2_distance(p, closest);
    for (byte i = 0; i < count; i++) {
        for (byte j = i + 1; j < count; j++) {
            for (byte k = j + 1; k < count; k++) {
                if (float2_in_triangle(p, points[i], points[j], points[k])) {
                    return p;
                }
            }
            const float2 on = float2_closest_on_line(p, points[i], points[j]);
            const float distance = float2_distance(p, on);
            if (distance < nearest) {
                nearest = distance;
                closest = on;
            }
        }
    }
    return nearest <= radius ? p : float2_add(closest, float2_multiply_float(float2_sub(p, closest), radius / nearest));
}
