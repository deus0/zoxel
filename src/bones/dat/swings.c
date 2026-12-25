// Swings: an arm's motions for actions (a punch, a place, eating), one entry each: its poses, its timing and its marks
//  - a swing goes from the guard back, out to land at its hit, holds, then recovers to the guard; through it 0 to 1,
//    over the action's swing time (SwingSpeed: its attack speed)
//  - its marks are its events (SwingMark, sys/swing_mark.c): the first is its hit, observers react (a punch's damage,
//    a place's block, eating's bites); the hand lands at the first
//  - a new skill's animation is a new kind here (and its observers in its module); a skill picks among kinds at
//    random each use (skills SkillSwings: a sword's cut or stab), its poses parameters, not frames: the arm's ik
//    reaches them wherever the body looks
//  - hits: its first mark lands an attack (melee_hit), not a draw's or a bite's
//  - played by ik/sys/swing.c (the arm's target, the body's twist)
#define zox_swing_punch 0
#define zox_swing_place 1
#define zox_swing_eat 2
#define zox_swing_drink 3
#define zox_swing_cut 4
#define zox_swing_stab 5
#define zox_swing_draw 6     // over the shoulder to the back: a worn weapon taken or put back at its mark (actions)
#define zox_swing_throw 7    // overarm: what's in the hand leaves it at its mark (a zoxball: pals)
#define zox_swing_kinds 8
#define zox_swing_marks_max 4

// the hand's place, of the arm's reach: out along the look, in to the body's middle, up; the body's turn (radians,
//  its arm's side forward); and the fist's roll about the arm's line (radians): 0 its thumb up the view (the palm in),
//  a quarter turn flat (the palm down), less than 0 turned up and out; and its pitch (radians) about the knuckles'
//  line: 0 the thumb up, less than 0 tipped forward along the arm (a stab's blade pointing ahead)
typedef struct {
    float out;
    float in;
    float up;
    float twist;
    float roll;
    float pitch;
} swing_pose;

typedef struct {
    swing_pose back;    // wound up
    swing_pose out;     // landed
    byte has_off;       // the off hand (the left) moves too: to off_back as this winds up, off_out as it lands
    swing_pose off_back;
    swing_pose off_out;
    float back_end;     // through the swing: gone back, going out
    float held_end;     // held out to, then recovering
    byte strike_ease;   // going out (zox_ease_*): out snaps a punch, in_out eases a place
    byte marks_count;
    float marks[zox_swing_marks_max];   // through the swing, its first the hit
    byte hits;          // its first mark an attack's hit (a punch, a cut, a stab)
} swing_data;

// raised (an item or skill held): a fighting guard, the fist ahead of the chin and the elbow bent down (at 0.95 of the
//  reach the arm was held up straight, a salute from outside, tst punch_views), still in the first person view
//  - 0.8 of the reach, the elbow ~75 degrees
//  - the hands kept out and down, the view's middle left clear to see what's hit (in 0.15 to 0.24 had the fists near
//    the crosshair, play test 2026-11-21): the guard ~70% of the way to the right edge on 16:9, ~60% down (the fov's
//    90 is up and down), still on a 4:3 screen (tst punch_motion)
//  - the fist turned in a little, toward the body (thumb up it read as a hand up against the sun)
//  - 0.3 up: at 0.27 the hand sat on the view's bottom edge, out of it as a body's build moved it 2mm (tst guard_pitch)
const swing_pose swing_guard = { 0.7f, -0.01f, 0.3f, 0, 0.35f };
// holding an item (a block): further out, to the side and lower, the view kept clear (as the guard's spot it covered
//  half of it, tst held_view)
const swing_pose swing_guard_held = { 0.85f, -0.22f, 0.12f, 0, 0.35f };

const swing_data swings[zox_swing_kinds] = {
    [zox_swing_punch] = {
        .back = { 0.45f, -0.04f, 0.05f, -0.35f, 0.15f },    // the fist pulled back low by the ribs, the body turned away
        .out = { 0.99f, 0.06f, 0, 0.3f, 1.57f },            // the arm straight, a little in, the body into it, the fist flat
        .back_end = 0.38f, .held_end = 0.62f, .strike_ease = zox_ease_out,
        .marks_count = 1, .marks = { 0.5f },        // the hit
        .has_off = 1,
        .off_back = { 0.8f, -0.03f, 0.25f, 0, 0.8f },   // the left reaching out ahead as the right winds up
        .off_out = { 0.5f, 0.0f, 0.3f, 0, 0.35f },      // and pulled back by the chin as it lands (the recoil)
        .hits = 1 },
    [zox_swing_place] = {
        .back = { 0.55f, 0.02f, 0.55f, -0.08f, 0.35f },     // the block lifted up by the head
        .out = { 0.95f, 0.02f, 0.05f, 0.15f, 1.2f },        // pressed out and down where the head looks, the palm down
        .back_end = 0.3f, .held_end = 0.66f, .strike_ease = zox_ease_in_out,
        .marks_count = 1, .marks = { 0.5f } },      // the block set
    [zox_swing_eat] = {
        .back = { 0.7f, 0.2f, -0.05f, 0, 0.35f },           // drawn in low by the chest
        .out = { 0.5f, 0.45f, 0.3f, -0.05f, 0.35f },        // at the mouth, under the eyes, in to the middle
        .back_end = 0.2f, .held_end = 0.82f, .strike_ease = zox_ease_in_out,
        .marks_count = 3, .marks = { 0.5f, 0.65f, 0.8f } },   // bites, the first eats it
    [zox_swing_drink] = {
        .back = { 0.7f, 0.2f, -0.05f, 0, 0.35f },           // drawn in low by the chest
        .out = { 0.5f, 0.45f, 0.35f, -0.05f, 0.9f },        // at the mouth, tipped
        .back_end = 0.2f, .held_end = 0.84f, .strike_ease = zox_ease_in_out,
        .marks_count = 4, .marks = { 0.4f, 0.55f, 0.7f, 0.86f } },  // sips, then lowered (its last)
    [zox_swing_cut] = {
        // a blade's cut: raised high by the head, then down and across to the left, the wrist not turned flat (the
        //  blade up its thumb, kept in view through it; a punch's roll laid it flat out of sight)
        .back = { 0.6f, -0.2f, 0.6f, -0.3f, -0.2f },        // raised over the right shoulder, the body turned away
        .out = { 0.9f, 0.25f, 0.05f, 0.35f, 0.7f },         // cut down across to the left, the body into it
        .back_end = 0.35f, .held_end = 0.6f, .strike_ease = zox_ease_out,
        .marks_count = 1, .marks = { 0.5f }, .hits = 1 },   // the hit
    [zox_swing_stab] = {
        // a blade's thrust: drawn back by the hip, then straight out where the head looks, the wrist tipped forward so
        //  the blade points ahead along the arm
        .back = { 0.4f, -0.05f, 0.1f, -0.35f, 0.2f, -1.2f },    // pulled back low, the point ahead
        .out = { 1.0f, 0.1f, 0.15f, 0.35f, 0.2f, -1.4f },       // the arm straight out, the body into it
        .back_end = 0.4f, .held_end = 0.62f, .strike_ease = zox_ease_out,
        .marks_count = 1, .marks = { 0.5f }, .hits = 1 },   // the hit
    [zox_swing_draw] = {
        // over the right shoulder, behind the head, to the back's hilt: held there a moment (the weapon taken or put
        //  back at the mark), then back to the guard
        .back = { -0.15f, 0.15f, 0.85f, -0.2f, 0.0f, 0.6f },
        .out = { -0.15f, 0.15f, 0.85f, -0.2f, 0.0f, 0.6f },
        .back_end = 0.4f, .held_end = 0.55f, .strike_ease = zox_ease_in_out,
        .marks_count = 1, .marks = { 0.45f } },     // its hand at the hilt
    [zox_swing_throw] = {
        // an overarm throw: the hand up by the head, still in the first person view (what it throws is seen), the body
        //  turned away, then over and out past the look, the body thrown into it; the off hand points at what it's
        //  thrown at, then pulls in
        .back = { 0.6f, -0.2f, 0.62f, -0.45f, 0.1f, 0.5f },
        .out = { 1.0f, 0.1f, 0.3f, 0.5f, 1.3f },
        .back_end = 0.45f, .held_end = 0.72f, .strike_ease = zox_ease_out,
        .marks_count = 1, .marks = { 0.58f },       // it leaves the hand
        .has_off = 1,
        .off_back = { 0.95f, -0.02f, 0.3f, 0, 1.2f },
        .off_out = { 0.45f, -0.05f, 0.1f, 0, 0.35f } },
};

static inline swing_pose swing_pose_lerp(swing_pose a, swing_pose b, float t) {
    return (swing_pose) { a.out + (b.out - a.out) * t, a.in + (b.in - a.in) * t, a.up + (b.up - a.up) * t,
        a.twist + (b.twist - a.twist) * t, a.roll + (b.roll - a.roll) * t, a.pitch + (b.pitch - a.pitch) * t };
}

// the off hand's swing: its own back and out, through the same timing
static inline swing_data swing_off(const swing_data* swing) {
    swing_data off = *swing;
    off.back = swing->off_back;
    off.out = swing->off_out;
    return off;
}

// a swing's pose, p through it: from the guard back, out to its hit, held, recovered to the guard
static inline swing_pose swing_pose_at(const swing_data* swing, float p, swing_pose guard) {
    const float hit = swing->marks[0];
    if (p < swing->back_end) {
        return swing_pose_lerp(guard, swing->back, zox_ease_between(zox_ease_in_out, 0, swing->back_end, p));
    }
    if (p < hit) {
        return swing_pose_lerp(swing->back, swing->out, zox_ease_between(swing->strike_ease, swing->back_end, hit, p));
    }
    if (p < swing->held_end) {
        return swing->out;
    }
    return swing_pose_lerp(swing->out, guard, zox_ease_between(zox_ease_in_out, swing->held_end, 1, p));
}
