# Colors

Colour maths and colour themes (src/colors, module `colorz`). Art and ui read colours from a theme by what they are
as colours, never hand set ones. The design and research: [plans/colors.md](../plans/colors.md).

## Colour types

- `color` (rgba bytes), `color_rgb`, HSV helpers (`fun/hsv.c`).
- OKLCH (`fun/oklch.c`): `color_rgb_to_oklch`, `oklch_to_color_rgb` (out of gamut: chroma lowered, lightness and hue
  kept), `hue_wrap`, `hue_toward(hue, target, amount)`. L 0-1, C 0-~0.37, H degrees. Even to the eye, so ramps and
  ranges in it mean what they say.

## Themes

`spawn_color_theme(world, owner, seed)` makes a `ColorTheme`, the owner's child (its old one deleted), with 36
colours as its children, each a `ColorEntity` with three tags:

| Tags | |
|---|---|
| harmony | `ColorBase`, `ColorAnalogous`, `ColorComplement`, `ColorSplit`, `ColorTriadic`, `ColorNeutral` |
| lightness | `ColorDark`, `ColorMid`, `ColorLight` (dark leans blue, light yellow) |
| chroma | `ColorMuted`, `ColorVivid` |

- Components: `Color`, `ColorLCH` (its OKLCH), `ColorTemperature` (-1 cool to 1 warm, 0 grey).
- Links: `ColorDarkerLink`, `ColorLighterLink`, `ColorChromaLink` (its other chroma), `ColorBaseLink`.
- A theme's mood from its seed: chroma scale 0.55-1.6, lightness shift ±0.06, so realms differ.

## Reading

```c
const color soil = find_color(world, realm, zox_id(ColorBase), zox_id(ColorMid), zox_id(ColorMuted), color_white);
const entity e = find_color_entity(world, realm, harmony, lightness, chroma);   // for its links
const color c = vary_color(soil, seed, 0.3f);   // a biome's or a kind's nudge, in OKLCH
```

The owner is a theme or has one as a child (a realm, the game's own).

## Who uses it

- The game (gam/zoxel/sys/colors.c): a realm's theme at its clear stage; materials (`theme_pick_soil`..) and the
  ui's element styles as picks of tags.
- The ui style ([uis.md](uis.md) Styles): its element styles' colours, picked from a theme, open ui restyled.
- Block shades (src/models/sys/block.c `block_shade`): painters' ramps in OKLCH.

## Tests and tools

- tst `colors_oklch`, `colors_themes` (12 seeds' themes far apart), `colors_hsv`.
- `bash bsh/tool.sh color_themes`: themes as a grid, tst/colorz/color_themes/color_themes.png.
