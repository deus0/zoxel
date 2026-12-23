# Places shaped by the layers above them (idea 2026-12-24, a proposal)

A place takes its character from what it lies in, then changes it a little by its own seed. Two towns in one desert are
related, a town over the mountains is another people's, and nothing is picked by hand.

## The layers
Each reads the one above and its own seed, never the ones beside it.

| Layer | Has today | Gives to what's in it |
|---|---|---|
| realm | seed, theme, song style | the theme and style everything varies from |
| continent | land, plates, a warm and a cold side, rain | its climate, later a culture: hue, names, building manner |
| region | its finer climate, biomes, mountains, highways | how remote it is, what is near (sea, mountain, a road) |
| biome | climate, plants, sky colour | materials, colours, instruments that suit it |
| town | seed, size, name, song, homes of many types | all of these, moved by its own seed |

## What reads them
- Song: style from the realm, mode and lead instrument from the biome (each style's own weights leant by warmth and rain),
  key from the region so towns close by are related, tune and calm from the town (done, [audio.md](../modules/audio.md)).
- Colours: a child theme a layer, the base hue moved ([colors.md](colors.md) has the biome's).
- Homes: walls and roofs from the biome's blocks, home types weighted by climate (steep roofs in snow, flat in deserts).
- Later people: names, clothes, food, what a town makes and sells ([towns.md](../design/towns.md)).

## How
- A link up, not copied values: a town links to its biome (`BiomeLink`, the climate at its middle picks it) and its region is
  its parent, the region links its continent. A reader walks up when it makes something.
- Leaning, not replacing: a layer moves weights and hues within a small range, so a realm stays one realm.
- Made as read and from seeds alone, so nothing new is saved. The world simulation ([world_simulation.md](world_simulation.md))
  can later change a layer, and what is made after follows it.

## Steps, each on its own
1. Towns link their biome (tst: a town's biome is the one its middle column has).
2. Songs: mode and lead leant by the biome's climate, key from the region. Writes a song a biome to listen to.
3. Homes' blocks and types by biome, pictures of a town in each.
4. Theme by biome, then by continent.

## Open
- How far apart: may a snow town play a desert realm's song at all, or only a colder one of it (proposed: the colder one)?
- Culture on the continent, or on territories once there are any?
