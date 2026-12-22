// The caves' worms, lengths in blocks, noise frequencies in cells a block (fun/plan.c)
#define cave_edge_joints 2              // tunnels crossing each edge between two regions
#define cave_joint_frequency 0.73       // of the noise that places joints, in cells a region
#define cave_joint_reach 8              // a joint's straight part either side of its edge; every other part of a worm
                                        //  stays this far inside its region, so it's over cave_radius_max
#define cave_radius_min 2.2f
#define cave_radius_max 4.6f
#define cave_radius_frequency 0.031     // how soon a tunnel widens and narrows
#define cave_step 6.0f                  // a segment's length
#define cave_turn 1.1f                  // radians a worm wanders off its way at most, under a right angle so it arrives
#define cave_turn_frequency 0.021
#define cave_settle 48.0f               // it wanders less from this far off its end
#define cave_slope 0.6f                 // blocks down a block along at most, walkable
#define cave_rise 0.35f                 // the wander up and down, as cave_slope
#define cave_rise_frequency 0.027
#define cave_cover 4.0f                 // ground left over a tunnel, everywhere but its mouth
#define cave_ground_step 4              // between the ground heights sampled over a segment
#define cave_noise_spread 2.6           // perlin keeps near its middle: stretched to reach both ends
#define cave_mouths_min 2               // ways up to the surface a region
#define cave_mouths_max 5
#define cave_mouth_size 32              // the dry ground a mouth takes, apart from mountains, towns and dungeons
#define cave_mouth_length 14.0f         // how far along it a mouth stays open to the sky
#define cave_mouth_tries 6              // places tried for a mouth, a wet one left
