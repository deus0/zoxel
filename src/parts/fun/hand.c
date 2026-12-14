// a hand's fingers: its realm part's finger model combined onto its palm, an entry a segment (sys/combine.c), each
//  segment a bone (sys/bones.c): the thumb's 2, then the index, middle, ring and pinky's 3, each segment down the last
#define hand_thumb_segments 2
#define hand_finger_segments 3
#define hand_segments (hand_thumb_segments + 4 * hand_finger_segments)

// a segment's finger, 0 the thumb
static inline byte hand_segment_finger(byte i) {
    return i < hand_thumb_segments ? 0 : 1 + (i - hand_thumb_segments) / hand_finger_segments;
}

// a segment's place down its finger, 0 on the palm
static inline byte hand_segment_index(byte i) {
    return i < hand_thumb_segments ? i : (i - hand_thumb_segments) % hand_finger_segments;
}

// a segment's corner, from the palm's (palm its corner, palm_size its size; s a segment's size): the fingers across the
//  palm's bottom from the thumb's side, each one's segments down from it; the thumb off the palm's outside edge (outside_low: the left hand's,
//  at the palm's low x) from a quarter down it, flush with its front (+z), its tip angled out (sys/combine.c)
static inline int3 hand_segment_place(byte i, int3 palm, int3 palm_size, int3 s, byte outside_low) {
    const byte f = hand_segment_finger(i), down = hand_segment_index(i);
    if (!f) {
        const int out = down * int_max(1, s.x / 2);
        return (int3) { outside_low ? palm.x - s.x - out : palm.x + palm_size.x + out,
            palm.y + (3 * palm_size.y) / 4 - (down + 1) * s.y, palm.z + palm_size.z - s.z };
    }
    const int across = (int) roundf((f - 1) * (palm_size.x - s.x) / 3.0f);
    return (int3) { outside_low ? palm.x + across : palm.x + palm_size.x - s.x - across, palm.y - (down + 1) * s.y,
        palm.z + (palm_size.z - s.z) / 2 };
}

// a hand part's finger: a model item under its realm part (a body's part is an instance of it, PartDefinitionLink)
static inline entity hand_finger_item(ecs* world, entity hand) {
    if (!zox_valid(hand) || !zox_has(hand, Hand)) {
        return 0;
    }
    const entity realm_hand = zox_get_link(world, hand, PartDefinitionLink);
    return zox_valid(realm_hand) ? zox_get_child_by_id(world, realm_hand, zox_id(ItemVox)) : 0;
}
