// the kinds of body part and gear slot (SlotType)
// TODO: Make this more dynamic
#define zox_slot_core 0
#define zox_slot_head 1
#define zox_slot_hips 2
#define zox_slot_lshoulder 3
#define zox_slot_lbicep 4
#define zox_slot_lforearm 5
#define zox_slot_lhand 6
#define zox_slot_rshoulder 7
#define zox_slot_rbicep 8
#define zox_slot_rforearm 9
#define zox_slot_rhand 10
#define zox_slot_lthigh 11
#define zox_slot_lcalf 12
#define zox_slot_lfoot 13
#define zox_slot_rthigh 14
#define zox_slot_rcalf 15
#define zox_slot_rfoot 16
#define zox_slot_hat 17
#define zox_slot_shirt 18
#define zox_slot_shorts 19
#define zox_slot_shoes 20
#define zox_slot_armour 21      // over the chest, over its shirt (a cuirass)
#define zox_slot_shoulder_guard 22  // over a shoulder (a pauldron)
#define zox_slot_gloves 23      // over a hand (a gauntlet)
#define zox_slot_leg_guard 24   // over a calf (a greave)
#define zox_slot_arm_guard 25   // over an upper arm (a rerebrace)
#define zox_slot_bracer 26      // over a forearm (a vambrace)
#define zox_slot_thigh_guard 27 // over a thigh (a cuisse)
#define zox_slot_back 28        // on the chest's back (a sword, when not held)

// what each kind of body part and gear slot is called, by its SlotType (zox_slot_head..)
static const char* slot_type_names[] = {
    "Core",
    "Head",
    "Hips",
    "Left Shoulder",
    "Left Bicep",
    "Left Forearm",
    "Left Hand",
    "Right Shoulder",
    "Right Bicep",
    "Right Forearm",
    "Right Hand",
    "Left Thigh",
    "Left Calf",
    "Left Foot",
    "Right Thigh",
    "Right Calf",
    "Right Foot",
    "Hat",
    "Shirt",
    "Shorts",
    "Shoes",
    "Armour",
    "Shoulder Guard",
    "Gloves",
    "Leg Guard",
    "Arm Guard",
    "Bracer",
    "Thigh Guard",
    "Back",
};

const char* slot_type_name(byte type) {
    return type < sizeof(slot_type_names) / sizeof(*slot_type_names) ? slot_type_names[type] : "unknown";
}
