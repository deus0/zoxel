// how far a portal stands off its surface, metres: nearer and the two flicker (z-fighting)
#ifndef portal_surface_offset
#define portal_surface_offset 0.01f
#endif

// a body goes through this far before it reaches the portal, metres: a view's near plane, or a bob of its head after
//  the physics, never sees behind it. It's still that far behind the one it comes out of, and goes back only past
//  twice it
#define portal_lead 0.03f

// a body coming out against its gravity (out of a floor) clears the portal by this, metres, its slowest
#define portal_exit_rise 0.15f
