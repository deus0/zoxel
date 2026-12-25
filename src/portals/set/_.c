// how far a portal stands off its surface, metres: nearer and the two flicker (z-fighting)
#ifndef portal_surface_offset
#define portal_surface_offset 0.01f
#endif

// a body goes through this far before it reaches the portal, metres: a view's near plane, or a bob of its head after
//  the physics, never sees behind it. It's still that far behind the one it comes out of, and goes back only past
//  twice it
#define portal_lead 0.03f

#define portal_back_speed 0.1f       // metres a second into the portal it came out of, slower and only its head went back

#define portal_side_room 0.15f       // metres either side of a body: with less it isn't moved to fit across a portal

// a body coming out against its gravity (out of a floor) clears the portal by this, metres, its slowest
#define portal_exit_rise 0.15f

static const float2 portal_door_size = { 1, 2 };     // a doorway's, metres: what one is unless its opener says
#define portal_open_time 0.3         // seconds it grows as it opens, shrinks as it closes (portal_open_in, portal_close)
#define portal_close_time 0.2

#define portal_surface_rate 0.2      // seconds between looks at what an attached portal is on
byte portal_stream_far = 6;          // chunk columns streamed round the way out, fewer than a player's (--portal-far)
#define portal_stream_distance 32.0f // metres from a camera to a portal, the ground past it loads (sys/stream.c)

// its views (sys/views.c)
byte portal_see_through = 1;        // the See Through Portals setting: off, only their colour (eve/settings.c)
#define portal_view_scale_least 0.1f
float portal_view_scale = 1;        // a view's picture to the screen it's seen on, across and up (--portal-scale)
float portal_view_distance = 48;    // metres a camera sees through a portal from, past it only its colour; 0 never (--portal-distance)
byte portal_view_rate = 1;          // frames to a view's picture, 1 every one (--portal-rate)
byte portal_views_most = 4;         // views a camera has at once, its nearest portals, then the ones seen in them (--portal-views)
byte portal_view_depth = 3;         // portals seen through one in another, past it only their colour (--portal-depth)
#define portal_view_depth_most 16
#define portal_eyes_reach 0.1f      // metres a headset's eyes are off its camera, at most
#define portal_view_keep 5.0        // seconds a view not wanted keeps its texture
#define portal_view_clip 0.02f      // metres behind the way out it draws from: no gap along the floor it stands on
