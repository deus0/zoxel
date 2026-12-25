#include "throw.c"
#include "use.c"
#include "icon.c"
#include "flight.c"
#include "catch.c"
#include "decide.c"
#include "collect.c"
#include "release.c"
#include "pose.c"
#include "recall.c"
#include "follow.c"
#include "guard.c"
#include "dress.c"
#include "journal.c"
#include "settings.c"

void zox_systems_pals(ecs* world) {
    // main thread: a stage each, they spawn effects and move who's caught
    zox_system_1(item_zoxball_system, zoxp_spawn, [in] timers.Activate, [in] items.Quantity, [none] pals.ItemZoxball);
    zox_system_1(pal_icon_system, zoxp_spawn, [in] textures.TextureData, [none] pals.PalIcon);
    zox_system_1(pal_slot_once_system, zoxp_spawn, [none] slots.DataDirty, [none] slots.Slot);
    zox_system_1(pal_use_system, zoxp_spawn, [in] core.TriggerActionA, [in] actions.ActiveAction);
    zox_system_1(zoxball_settle_system, zoxp_spawn,
        [in] transforms3.Position3D, [in] physics3.Velocity3D, [in] physics.Grounded, [in] timing.ClockDelta,
        [out] pals.ZoxballTime, [out] pals.ZoxballBeats, [out] pals.ZoxballOpen, [out] transforms.Scale1,
        [none] pals.ZoxballSettling);
    zox_system_1(zoxball_beam_system, zoxp_spawn,
        [in] timing.ClockDelta, [out] pals.ZoxballTime, [out] pals.ZoxballBeats, [out] pals.ZoxballOpen,
        [out] transforms3.Position3D, [none] pals.ZoxballBeaming);
    zox_system_1(zoxball_hand_empty_system, zoxp_spawn, [out] pals.ZoxballHandEmpty);
    zox_system_1(zoxball_in_hand_system, zoxp_spawn,
        [in] timing.ClockDelta, [out] pals.ZoxballTime, [out] transforms3.Position3D, [none] pals.ZoxballInHand);
    zox_system_1(zoxball_flight_system, zoxp_spawn,
        [in] transforms3.Position3D, [in] physics3.Velocity3D, [in] physics.Grounded, [in] timing.ClockDelta,
        [out] pals.ZoxballTime, [out] pals.ZoxballFrom, [none] pals.ZoxballFlying);
    zox_system_1(zoxball_missed_system, zoxp_spawn,
        [in] transforms3.Position3D, [in] timing.ClockDelta, [out] pals.ZoxballTime, [out] transforms.Scale1,
        [none] pals.ZoxballMissed);
    zox_system_1(zoxball_catch_system, zoxp_spawn,
        [in] timing.ClockDelta, [in] pals.ZoxballFrom, [in] pals.ZoxballTo, [out] pals.ZoxballTime, [out] pals.ZoxballOpen,
        [out] pals.ZoxballTilt, [out] pals.ZoxballGlow, [out] transforms3.Position3D, [none] pals.ZoxballCatching);
    zox_system_1(zoxball_drop_system, zoxp_spawn,
        [in] transforms3.Position3D, [in] physics3.Velocity3D, [in] physics.Grounded, [in] timing.ClockDelta,
        [out] pals.ZoxballTime, [out] pals.ZoxballHolds, [none] pals.ZoxballDropping);
    zox_system_1(zoxball_decide_system, zoxp_spawn,
        [in] transforms3.Position3D, [in] timing.ClockDelta, [in] pals.ZoxballHolds, [out] pals.ZoxballTime,
        [out] pals.ZoxballBeats, [out] pals.ZoxballOpen, [out] pals.ZoxballTilt, [out] pals.ZoxballGlow,
        [none] pals.ZoxballDeciding);
    zox_system_1(zoxball_sealed_system, zoxp_spawn,
        [in] transforms3.Position3D, [in] timing.ClockDelta, [out] pals.ZoxballTime, [out] pals.ZoxballOpen,
        [out] pals.ZoxballTilt, [out] pals.ZoxballGlow, [none] pals.ZoxballSealed);
    zox_system_1(zoxball_collect_system, zoxp_spawn,
        [in] timing.ClockDelta, [in] pals.ZoxballFrom, [out] pals.ZoxballTime, [out] transforms3.Position3D,
        [out] transforms3.Rotation3D, [out] transforms.Scale1, [none] pals.ZoxballCollecting);
    zox_system_1(pal_release_system, zoxp_spawn,
        [in] pals.PalFrom, [in] pals.PalSpot, [out] pals.PalReleased, [out] transforms3.Position3D,
        [out] physics3.Velocity3D, [out] transforms.Scale1);
    zox_system_1(pal_recall_system, zoxp_spawn,
        [in] pals.PalFrom, [out] pals.PalRecalled, [out] transforms3.Position3D, [out] physics3.Velocity3D,
        [out] transforms.Scale1);
    zox_system_1(pal_follow_system, zoxp_spawn,
        [in] transforms3.Position3D, [in] physics3.Velocity3D, [in] ai.Behaviour, [out] ai.TargetPosition,
        [out] ai.MoveSpeed, [out] ai.MoveToBuffer, [out] pals.PalStuck, [none] pals.PalSummoned, [none] !pals.PalReleased);
    zox_system_1(pal_guard_system, zoxp_spawn,
        [in] transforms3.Position3D, [in] combat.CombatState, [out] ai.Behaviour, [none] pals.PalSummoned,
        [none] !pals.PalReleased);
    // writable, beside the other journals' (after its owner's character's own, controllers3)
    zox_system_immediate(pals_journal_system, zoxp_writable, 0);
    pals_settings_events(world);
    zox_system_1(zoxball_pose_system, zoxp_spawn,
        [in] pals.ZoxballOpen, [in] pals.ZoxballTilt, [out] pals.ZoxballGlow, [none] pals.Zoxball);
}
