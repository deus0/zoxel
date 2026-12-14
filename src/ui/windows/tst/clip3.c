// tst: window_list_clip3, a 3D window list's rows are cut at its edges, as a 2D one's (its Mask, LayoutClip)
//  - the Parts window's scrolled grid drew past its window's top and bottom on a headset (3D lists weren't clipped)
//  - a list of 12 rows, 4 shown, in a 3D window, moved off its centre (a 3D element's Position2 is a share of its
//      canvas's width, a 2D one's in its heights: its mask was put off its list): each shown row's clip is its list's rectangle, in canvas pixels
//      (LayoutClip, by where the list is in 3D) and in the row's own mesh plane (element3_clip, ui3D.frag cuts there)

int zox_tst_clip3_frames = 0;
entity zox_tst_clip3_list = 0;

// e's centre off its canvas3's, in the canvas's plane (metres)
static float3 zox_tst_clip3_at(ecs* world, entity canvas, entity e) {
    return float4_rotate_float3(quaternion_inverse(zox_getv(canvas, Rotation3D)),
        float3_sub(zox_getv(e, Position3D), zox_getv(canvas, Position3D)));
}

static byte zox_tst_window_list_clip3_ready(ecs* world) {
    zox_tst_waiting = "the fixture canvas";
    const entity fixture = zox_tst_ui_fixture_canvas(world);
    if (!fixture) {
        return 0;
    }
    if (!zox_tst_clip3_list) {
        SpawnListElement rows[12];
        for (int i = 0; i < 12; i++) {
            rows[i] = (SpawnListElement) { .text = "A row much wider than it is tall", .type = list_element_type_button };
        }
        const byte was3D = zox_huds3D;
        zox_huds3D = 1;
        zox_tst_clip3_list = spawn_window_list_on(world, prefab_window, fixture, "Clip", 24, 18,
            (ClickEvent) { button_event_close_window }, 1, 0, 0, zox_alignment_centre, float2_half, byte2_single(4),
            NULL, rows, 12, 4).y;
        zox_huds3D = was3D;
        zox_setv(zox_tst_clip3_list, LayoutPosition, ((int2) { -30, 0 }));
    }
    zox_tst_waiting = "its rows placed";
    if (++zox_tst_clip3_frames < 8) {
        return 0;
    }
    const entity list = zox_tst_clip3_list;
    const entity canvas = zox_get_parent_by_id(world, list, zox_id(Canvas3));
    zox_tst_check(zox_valid(canvas) && zox_has(list, Mask), "the list isn't masked in a 3D window");
    if (!zox_valid(canvas)) {
        return 1;
    }
    const float2 size = int2_to_float2(zox_getv(canvas, LayoutSize));
    const float metres = zox_getv(canvas, Scale1) / size.y;
    const int2 list_size = zox_getv(list, LayoutSize);
    const float3 list_at = zox_tst_clip3_at(world, canvas, list);
    const float4 expected = { list_at.x - list_size.x * 0.5f * metres, list_at.x + list_size.x * 0.5f * metres,
        list_at.y - list_size.y * 0.5f * metres, list_at.y + list_size.y * 0.5f * metres };
    int rows = 0, off_pixels = 0, off_plane = 0;
    iter it = zox_children(world, list);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity row = it.entities[i];
            if (!zox_has(row, Button) || zox_getv(row, Invisible)) {
                continue;
            }
            rows++;
            const int4* clip = get_layout_clip(world, row);
            const int4 pixels = { (int) roundf(size.x * 0.5f + expected.x / metres), (int) roundf(size.x * 0.5f + expected.y / metres),
                (int) roundf(size.y * 0.5f + expected.z / metres), (int) roundf(size.y * 0.5f + expected.w / metres) };
            if (!clip || abs(clip->x - pixels.x) > 1 || abs(clip->y - pixels.y) > 1 || abs(clip->z - pixels.z) > 1 ||
                abs(clip->w - pixels.w) > 1) {
                off_pixels++;
                zox_log("[tst] window_list_clip3: a row's clip [%i %i %i %i], the list's [%i %i %i %i]",
                    clip ? clip->x : -1, clip ? clip->y : -1, clip ? clip->z : -1, clip ? clip->w : -1,
                    pixels.x, pixels.y, pixels.z, pixels.w);
            }
            const float4 plane = element3_clip(world, row);
            const float3 at = zox_tst_clip3_at(world, canvas, row);
            const float tolerance = 1.5f * metres;
            if (fabsf(plane.x + at.x - expected.x) > tolerance || fabsf(plane.y + at.x - expected.y) > tolerance ||
                fabsf(plane.z + at.y - expected.z) > tolerance || fabsf(plane.w + at.y - expected.w) > tolerance) {
                off_plane++;
            }
        }
    }
    zox_tst_check(fabsf(list_at.x) > metres, "the list is at its window's centre [%.3f]", list_at.x);
    zox_tst_check(rows == 4, "[%i] rows shown, not [4]", rows);
    zox_tst_check(!off_pixels, "[%i] rows' LayoutClip isn't their list's rectangle", off_pixels);
    zox_tst_check(!off_plane, "[%i] rows' clip in their mesh plane isn't their list's rectangle", off_plane);
    return 1;
}
