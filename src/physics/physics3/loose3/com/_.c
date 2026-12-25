// a hold of a loose body, by a body's hand: a spring from a point on it to a place that goes with the holder
//  - every push it gives the body its holder gets back; it's no stronger than its strength: what's too heavy or jerked
//    stays behind its place
typedef struct {
    entity body;        // the loose one
    float3 at;          // where on it, its space from its middle
    float3 to;          // where that's wanted, the world, as its holder is now
    float3 carry;       // metres a second that place moves past its holder (its holder turning)
    float3 press;       // a palm on it, not a grip: it only pushes, this way (the world), zero: a grip, any way
    float4 turn;        // it's held turned so, as strong as twist
    float3 spin;        // radians a second that turns
    float strength;     // newtons at most
    float twist;        // newton metres at most, 0 it hangs free
    float3 force;       // newtons it gave the body last frame
    float3 stopped;     // metres a second its holder was stopped by it, too heavy to come
    float off;          // metres its place was off
} grip3;

zox_tag(Loose3D);               // a body others push, hold and stand on: its Bounds3D turned, its Mass
zoxc_arrayd(Grips3D, grip3);    // on a body that stands (Balanced): what its hands hold
zoxc_byte(OnLoose3D);           // it stands on a loose one: ground it is to it, its terrain doesn't know

void zox_components_loose3(ecs* world) {
    zoxd_tag(Loose3D);
    zoxd_arrayd(Grips3D);
    zoxd_byte(OnLoose3D);
}
