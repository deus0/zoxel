// hips: a pelvis, the full width up high where the chest's waist sits in it, a narrower core its full height between
//  the legs, and a socket each side below where the thighs hang (mirrored left to right, tst model_shapes)
entity spawn_blueprint_hips(
    ecs* world,
    byte3 nsize,
    byte depth,
    color skin_color)
{
    const byte3 middle = byte3_half(nsize);
    const byte dx = 2 * (nsize.x / 8), third = nsize.y / 3;    // even, so the sockets halve evenly (mirrored)
    byte3 lobes[] = {
        middle, middle,
        middle, { nsize.x / 2, nsize.y, (4 * nsize.z) / 5 },
        { middle.x - dx, third, middle.z }, { 2 * dx, 2 * third, (4 * nsize.z) / 5 },
        { middle.x + dx, third, middle.z }, { 2 * dx, 2 * third, (4 * nsize.z) / 5 },
    };
    upper_lobe(nsize, &lobes[0], &lobes[1]);
    const entity shapes[4] = { 0 };
    return spawn_blueprint_lobes(world, "hips", skin_color, shapes, depth, lobes, 4);
}
