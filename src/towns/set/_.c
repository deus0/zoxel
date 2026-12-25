// homes
byte home_smash_max = 0;    // smashable blocks (BlockSmash: crates, pots) in a home, up to this many: a game's own rule
// portal houses (fun/portal_house.c)
#define portal_house_size 7         // blocks a side
#define portal_house_height 7       // its walls, its roof on top: a doorway's portal and a block over it
#define portal_house_tries 48       // places tried for one in its town
#define portal_house_color ((color) { 150, 110, 235, 255 })
// which towns they join (fun/portal_pairs.c, sys/portals.c)
#define town_portals_side 8         // regions a side of the squares towns are paired by
#define town_portals_group 4        // squares a side of the groups squares are paired in: how far a portal can lead
#define town_portals_square_most (town_portals_side * town_portals_side)   // towns in one
#define town_portals_reach 96.0f    // metres from a camera to a portal house, its other end is looked for
