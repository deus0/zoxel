// NOTE: packed, so keys are unique within a 65536 x 65536 window (hashmaps only store the hash)
//  - the old linear hash collided at [1,-109] apart
static inline uint get_int2_hash(int2 input) {
    return (((uint) input.x & 0xffff) << 16) |
        ((uint) input.y & 0xffff);
}
