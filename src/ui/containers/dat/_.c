int2 calculate_grid_size(byte2 grid_size, byte icon_size, byte2 padding, byte2 margins) {
    return (int2) {
        padding.x * (grid_size.x - 1)
        + icon_size * grid_size.x
        + margins.x * 2,
        padding.y * (grid_size.y - 1)
        + icon_size * grid_size.y
        + margins.y * 2
    };
}
