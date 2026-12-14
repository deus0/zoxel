# Colours: realm themes

No hand set colours in art: a realm has a colour theme, made from its seed, and art reads its colours by what they
are as colours (their tags), so every realm differs and its blocks, plants and lights fit together.

## The theme (src/colors)

- `spawn_color_theme(world, owner, seed)`: a `ColorTheme` entity, the owner's child, its colours its children.
- Every colour a harmony, a lightness and a chroma tag: 6 x 3 x 2 = 36 colours.
  - harmony, its hue from the theme's base hue: `ColorBase`, `ColorAnalogous` (30), `ColorComplement` (180),
    `ColorSplit` (150 or 210), `ColorTriadic` (120 or 240), `ColorNeutral` (near grey, a tint of the base)
  - lightness: `ColorDark`, `ColorMid`, `ColorLight`; dark leans cool (hue toward blue), light warm (toward yellow)
  - chroma: `ColorMuted`, `ColorVivid`, scaled by the theme (some realms muted overall)
- Each keeps `ColorLCH` (its OKLCH) and `ColorTemperature` (-1 cool, 1 warm, 0 grey) to pick by.
- Links between them: `ColorDarkerLink`, `ColorLighterLink` (its shade and highlight), `ColorChromaLink` (its
  other chroma), `ColorBaseLink` (the base's of its tone).
- `find_color(world, owner, harmony, lightness, chroma, fallback)`, `find_color_entity` for its links;
  `vary_color(color, seed, amount)` nudges one (a biome's, a kind's) in OKLCH.

## The game (gam/zoxel/sys/colors.c)

- The theme made at the realm's clear step, before biomes and blocks read it.
- Materials as picks of tags (game data): soil base mid muted, grass complement mid vivid, sand analogous light
  muted, stone neutral mid muted, petals triadic light vivid, ores split light vivid, ...
- Biomes vary their realm's colours by their seeds (`vary_color`).

## Why OKLCH

- HSV's value isn't lightness: a yellow and a blue of one value look far apart, so a ramp in it goes muddy. OKLCH's
  lightness, chroma and hue look even, so ranges in it mean what they say (Tailwind v4, Radix and Culori use it).
- Out of screen gamut, its chroma is lowered, lightness and hue kept.
- Ramps hue shift: shadows toward blue or violet, highlights toward yellow, 10 to 25 degrees reads natural.

Research:
- [A Guide to Color Palettes](https://hexdocs.pm/color/palettes.html): cosine, anchor and harmony methods.
- [Why HSL is broken and how OKLCH fixes it](https://hackernoon.com/why-hsl-is-broken-for-design-systems-and-how-oklch-fixes-it)
- [Exploring the OKLCH ecosystem](https://evilmartians.com/chronicles/exploring-the-oklch-ecosystem-and-its-tools)
- [GameDev.net: Color Palettes](https://gamedev.net/tutorials/visual-arts/color-palettes-r4964): hue shifted ramps.
- [Pixel art palette generator](https://ziva.sh/tools/pixel-art-palette-generator): shift amounts.
- [PalettePainter](https://github.com/chickensoft-games/PalettePainter): ramps on Slynyrd's principles.

## Tools and tests

- `bash bsh/tool.sh color_themes`: 12 seeds' themes as a grid, tst/colorz/color_themes/color_themes.png (a row a seed, a block a
  harmony, dark mid light down, muted vivid across).
- tst colors_oklch (conversion, a theme's tags and links), colors_themes (12 seeds' themes apart: the closest pair
  over 0.06 OKLab apart, the mean over 0.12; ramps and chromas sane).

## UI style

Built: element styles under the ui style, linked by what they style, restyled on a change ([uis.md](../modules/uis.md)
Styles). The game picks each element style's colours from its theme: its own at boot, its realm's from the biomes
stage.

## Next

- Block shades nodes from the theme: a vox's shades its colour's darker and lighter links, not a brightness scale.
- Skills and debuffs from the theme (gam/zoxel/sys/skills.c still sets its own).
- A biome its own theme from its realm's (a child theme, the base hue moved).
- Hue node (flowers' petals) from the vox's SecondaryColor (the realm's petal pick).
