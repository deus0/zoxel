# Colors

Colour maths and colour themes (src/colors, module `colorz`). Art and ui read colours from a theme by what they are
as colours, never hand set ones. What it should look like:
[design/colors.md](../design/colors.md). Research and what's next: [plans/colors.md](../plans/colors.md).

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
- Links, made with the theme: `ColorDarkerLink`, `ColorLighterLink`, `ColorChromaLink` (its other chroma), `ColorBaseLink`,
  and `ColorMatchLinks`, the many it goes with.
- A theme's mood from its seed: chroma scale 0.55-1.6, lightness shift ±0.06, so realms differ.

### Colours that go together

`link_theme_matches` links each colour to its matches (`ColorMatchLinks`): the vivid colours at least 75 degrees round the
wheel from it, of another lightness. A neutral has no hue to speak of and goes with every vivid colour.

A block takes its colours so (`spawn_model_motif`, src/models/ins/block_motif.c):

1. Its primary, `Color`, is its material's pick from the theme, varied by its seed.
2. `find_nearest_color_entity` finds the theme colour most like it, whose links are read. A mixed or varied colour has one too.
3. `find_color_match(world, colour, seed, 0)` follows a link by the seed: its `SecondaryColor`.
4. For a triad, `find_color_match(world, colour, seed, second)` follows another, 40 degrees or more from the second: its
   `TertiaryColor`.

A pick is ranked by what each colour is, not its place in the links, so a seed gives the same colours each run.

## Reading

```c
const color soil = find_color(world, realm, zox_id(ColorBase), zox_id(ColorMid), zox_id(ColorMuted), color_white);
const entity e = find_color_entity(world, realm, harmony, lightness, chroma);   // for its links
const color c = vary_color(soil, seed, 0.3f);   // a biome's or a kind's nudge, in OKLCH
const entity second = find_color_match(world, find_nearest_color_entity(world, realm, soil), seed, 0);   // goes with it
```

The owner is a theme or has one as a child (a realm, the game's own).

## Who uses it

- The game (gam/zoxel/colors/sys/colors.c): a realm's theme at its clear stage; materials (`theme_pick_soil`..) and the
  ui's element styles as picks of tags.
- The ui style ([uis.md](uis.md) Styles): its element styles' colours, picked from a theme, open ui restyled.
- Solid blocks' second and third colours (above).
- Block shades (src/models/sys/block.c `block_shade`): painters' ramps in OKLCH.

## Tests and tools

- tst `colors_oklch` (its matches too), `block_motif` (a block's three hues apart, its first the most of it),
  `colors_themes` (12 seeds' themes far apart), `colors_hsv`.
- `bash bsh/tool.sh color_themes`: themes as a grid, out/color_themes/<seed>_color_themes.png (the game's `--color-themes`, src/colors/dbg).
