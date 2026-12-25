// what a body does with its hands: nothing, one held out to something, held and carried (dragged, if it's too heavy), pushed
enum { handling_none, handling_reach, handling_hold, handling_push };
// a hand's: the body's animation has it, on its way, on it, let go
enum { limb_free, limb_reaching, limb_on, limb_bracing, limb_letting };
#define handling_bend_lean 1.25f        // radians its upper body goes over, bent all the way (sys/arm_control.c)

typedef struct {
    entity body;        // the loose body it's at (physics3/loose3), 0 with a point
    float3 point;       // in the world, reached for without a body
    byte kind;
    byte hands;         // how many it takes
    byte lifts;         // not too heavy: it's carried
    byte braces;        // a hand of it is on a wall
    byte leans;         // more than a hair
    byte limbed;        // its limbs are found: not till its bones are there, and again once they're new
    float time;         // seconds its hands have had it
    float3 place;       // where its middle's held, the body's space, on its way to where it's carried
    float4 turn;        // and turned
    float4 level;       // on its way to: level, facing its body as it did when it was taken
    float3 load;        // metres a second squared it's pulled by, eased: what it leans against
    float3 lean;        // its upper body's (1 is 45 degrees)
    float bend;         // 0 .. 1 bent down to reach
} body_handling;
zoxc(Handling, body_handling);      // on a near body's skeleton (handling/sys/handling.c)

typedef struct {
    byte state;
    entity body;        // what it's on: 0 the world's
    float3 at;          // where on it, its space from its middle (the world's: there)
    float3 out;         // the way out there
    float3 palm;        // where its palm is now, its body's space
    float3 going;       // metres a second as it was let go
    float blend;        // of the arm, its animation's the rest
    float stretched;    // seconds it couldn't reach what it's on
    float braced;       // metres from its shoulder as it met a wall
    byte down;          // let go of a wall: it goes down in front of it before its arm's its own
} limb_hold;
zoxc(LimbHold, limb_hold);          // on a shoulder, or the head of a body without arms

// what's in a limb's way in the world: it asks, its terrain (terrains/*/collisions/sys/probe.c) and what's loose
//  (sys/probe.c) answer by its next frame, the nearest is it
typedef struct {
    float3 from, to;
    float3 point, normal;
    entity body;        // the loose one that's there, 0 its terrain
    byte asks, hit;
} surface_probe;
zoxc(SurfaceProbe, surface_probe);

static inline void surface_probe_found(surface_probe* probe, entity body, float3 point, float3 normal) {
    if (!probe->hit || float3_distance(probe->from, point) < float3_distance(probe->from, probe->point)) {
        probe->hit = 1;
        probe->body = body;
        probe->point = point;
        probe->normal = normal;
    }
}

// the terrain under a limb's body
static inline entity surface_probe_terrain(ecs* world, entity limb) {
    const entity skeleton = zox_get_link(world, limb, SkeletonLink);
    const entity body = zox_valid(skeleton) ? zox_get_parent(world, skeleton) : 0;
    return zox_valid(body) ? zox_get_link(world, body, TerrainLink) : 0;
}

void zox_components_handling(ecs* world) {
    zoxd(Handling);
    zoxd(LimbHold);
    zoxd(SurfaceProbe);
}

void limbs_remove(ecs* world, entity skeleton);
