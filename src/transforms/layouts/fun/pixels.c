// A 2D element's layout is its centre and size in whole pixels, so an odd size's edges would fall half way across
//  pixels: rasterised, each edge rounded one way or the other, and a resize a pixel at a time (odd, even, odd) flickered
//  its kept edge a pixel back and forth. Its odd pixel goes to the side away from its anchor instead, both edges whole:
//  a child placed size / 2 in from its parent's edge (the usual way) is flush with that edge, whichever it is.
//  - layout_system draws it there (layout_pixel_offset), resizes keep an edge with layout_resized_centre

// how far its drawn centre is from its layout centre on one axis: half a pixel for an odd size on a centred mesh
float layout_pixel_offset(int size, float anchor, float mesh_low) {
    if (!(size & 1) || mesh_low != 0.5f) {
        return 0;
    }
    return anchor > 0.5f ? -0.5f : 0.5f;
}

// its low edge (left or bottom) from its centre, on one axis
int layout_low_edge(int position, int size, float anchor) {
    return position - (anchor > 0.5f ? (size + 1) / 2 : size / 2);
}

// its centre from its low edge, on one axis
int layout_centre_from_low(int low, int size, float anchor) {
    return low + (anchor > 0.5f ? (size + 1) / 2 : size / 2);
}

// its centre, resized on one axis: sign 1 keeps its low edge (grows from it: a right or top handle), -1 its high one,
//  0 round its centre; the kept edge stays on the same pixel whatever the sizes
int layout_resized_centre(int position, int size, int resized, int sign, float anchor) {
    if (!sign) {
        return position;
    }
    int low = layout_low_edge(position, size, anchor);
    if (sign < 0) {
        low += size - resized;
    }
    return layout_centre_from_low(low, resized, anchor);
}
