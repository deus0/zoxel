zoxc_float3(IKTarget);  // on a shoulder bone: the point in the world its hand reaches for (a thigh's: its foot)
zoxc_float(IKWeight);   // on a shoulder bone: 0 its animation, 1 the hand on IKTarget (a thigh's: its foot)
zoxc_float3(IKPole);           // on a shoulder bone, optional: the way its elbow points, in the world (a swing's: under the view), else down, back and out from the chest
zoxc_float4(IKTargetRotation);   // on a shoulder bone, optional: the hand turns to it (an XR controller's), its rest down along its forward (-z)
zox_tag(IKHeld);        // on a shoulder bone: a driver holds its target (XR hands), a punch leaves it be
zoxc_float3(PalmTarget);    // on a skeleton: a point in the world its right palm's held out to (skeleton_palm_out)
zoxc_float(PalmHold);       // seconds it's held out yet, a driver keeps it up
zoxc_float(PalmBlend);      // 0 its guard or swing, 1 the palm out
zox_tag(PlantFeet);     // on a skeleton: its feet stay planted in the world as the body moves, stepping after it (sys/feet.c): a near body's, XR's
zoxc_float3(FootPlant);     // on a thigh bone: where its foot is planted in the world (stepping: where it lands)
zoxc_float3(FootFacing);    // on a thigh bone: the way its foot points in the world, held while it's planted
zoxc_float3(FootStepFrom);  // on a thigh bone: where its foot's step started
zoxc_float(FootStep);       // on a thigh bone: its foot's step, 0 planted, rising to 1 as it lands (under 0 its turn next)
zoxc_float(FootLift);       // on a thigh bone: the ground under its foot over the body's feet (a step), from the terrain (collision_feet)
zoxc_float4(SpineLean);     // on a skeleton: its chest turned about its hips (the upper body leaning), the hips upright
zoxc_float3(HipsShift);     // on a skeleton: its hips moved in its space (bending: back; crouching: down), the feet stay
zox_tag(LookLean);          // on a skeleton: its first person look leans its upper body (back looking up), its head turned back (sys/spine.c)

void zox_components_ik(ecs* world) {
    zoxd_float3(IKTarget);
    zoxd_float(IKWeight);
    zoxd_float3(IKPole);
    zoxd_float4(IKTargetRotation);
    zoxd_tag(IKHeld);
    zoxd_float3(PalmTarget);
    zoxd_float(PalmHold);
    zoxd_float(PalmBlend);
    zoxd_tag(PlantFeet);
    zoxd_float3(FootPlant);
    zoxd_float3(FootFacing);
    zoxd_float3(FootStepFrom);
    zoxd_float(FootStep);
    zoxd_float(FootLift);
    zoxd_float4(SpineLean);
    zoxd_float3(HipsShift);
    zoxd_tag(LookLean);
}
