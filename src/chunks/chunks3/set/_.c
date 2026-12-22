#include "color.c"
#include "raycast.c"
#include "scale.c"
#include "lod.c"
// issue is the character depth is set by blockvox depth atm
byte character_depth = 5;
byte terrain_depth = 4;
byte2 terrain_depth_limits = (byte2) { 2, 5 };
