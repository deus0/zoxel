#include "arm_ik.c"
#include "spine.c"
#include "swing.c"
#include "feet.c"
#include "leg_ik.c"
#include "head_steady.c"

void zox_systems_ik(ecs* world) {
    // the right arm's guard while raised, a swing (dat/swings.c) as a motion
    zox_system(
        swing_ik_system,
        zoxp_follow,
        [in] bones.SwingStart,
        [in] bones.SwingSpeed,
        [in] bones.RaiseShoulder,
        [in] bones.SwingKind,
        [out] bones.SpineTwist,
        [none] bones.Skeleton
    );
    // a first person look leaning the upper body (back looking up), before the lean's placed
    zox_system(
        look_lean_system,
        zoxp_follow,
        [none] bones.Skeleton
    );
    // the upper body leaning about the hips, the hips shifted (XR's body bending and crouching)
    zox_system(
        spine_lean_system,
        zoxp_follow,
        [in] SpineLean,
        [in] HipsShift,
        [none] bones.Skeleton
    );
    // the upper body turned (a punch's), after its lean: the hips and head turned back
    zox_system(
        spine_twist_system,
        zoxp_follow,
        [in] bones.SpineTwist,
        [out] bones.SpineTwistHead,
        [none] bones.Skeleton
    );
    // a head level and on its look, its chest leaned and turned by now
    zox_system(
        head_steady_system,
        zoxp_follow,
        [in] transforms3.Position3D,
        [out] transforms3.LocalRotation3D,
        [none] bones.HeadBone,
        [none] !bones.HeadHeld
    );
    // feet planted as the body moves (PlantFeet: a near body's, XR's), stepping after it
    zox_system(
        feet_plant_system,
        zoxp_follow,
        [in] rendering3.BoneLinks,
        [in] bones.WalkState,
        [in] bones.SwingPhase,
        [in] bones.SwingBlend,
        [in] bones.CrouchBlend,
        [in] bones.RunBlend,
        [in] bones.AirBlend,
        [out] bones.FeetDrop,
        [out] bones.WalkBob,
        [none] bones.Skeleton,
        [none] PlantFeet
    );
    // after physics moved the body and the drivers wrote targets (punch zoxp_update, XR hands zoxp_follow), before
    //  the hierarchy places the bones: the weight blends over the animation
    zox_system(
        arm_ik_system,
        zoxp_locals,
        [in] IKTarget,
        [in] IKWeight,
        [in] transforms3.Position3D,
        [out] transforms3.LocalRotation3D,
        [none] bones.ShoulderBone
    );
    zox_system(
        leg_ik_system,
        zoxp_locals,
        [in] IKTarget,
        [in] IKWeight,
        [in] transforms3.Position3D,
        [out] transforms3.LocalRotation3D,
        [none] bones.ThighBone
    );
}
