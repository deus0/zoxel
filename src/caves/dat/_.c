// a piece of a worm: everything within its radius of the line from start to end is open, in blocks
typedef struct {
    float3 start;
    float3 end;
    float radius;
} CaveSegment;
