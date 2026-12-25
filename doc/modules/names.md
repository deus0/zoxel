# Names

Names made from a seed, and names found by name. `generate_name` builds a syllable name from a seed, 2 to 4 syllables
from its table; `generate_grim_name` makes a dungeon name as two words run together ("Grimhollow"). To find and show
names: `name_is` compares ignoring case with `_` for a space, `name_text` capitalises each word for game text,
`child_named` finds a child entity by its `ZoxName`.

## Components
| Component | What it holds |
|---|---|
| `Name` | a tag, no data |
| `GenerateName` | a tag event, no data: its name to make from its seed (a town makes its homes apart, GenerateTown); the system removes it when done |

## Systems and events
| Name | File | What it does |
|---|---|---|
| `generate_name_system` | `src/names/sys/generate.c`, registered in `sys/_.c` | for each entity with `GenerateName` (query update, [in] core.Seed, [out] core.ZoxName), writes the syllable name of its seed into its `ZoxName` and removes the tag |

## Functions others use
All three of `src/names/fun/names.c` are used outside the module (git grep):

- `name_text`, shows a name each word capitalised ("bronze coin" to "Bronze Coin"): `src/actions/eve/give.c`,
  `src/actions/ui/sys/castbar.c`, `src/ai/eve/summon.c`, `src/dialogues/ins/ui.c`, `src/items/ui/eve/icon.c`,
  `src/logs/fun/log.c`, `src/npcs/tst/quest_dialogue.c`, `src/parts/sys/tooltip.c`, `src/quests/ui/fun/tracker.c`,
  `src/skills/ui/sys/tooltip.c`, `src/stats/sys/world_labels.c`, `src/stats/ui/eve/icon.c`, `src/stats/ui/sys/labels.c`
- `name_is`, whether a name is the one asked for, case ignored, `_` a space: `gam/zoxel/characters/tst/parts/_.c`,
  `src/ai/eve/summon.c`
- `child_named`, a parent's first child with a tag and `ZoxName` matching: `gam/zoxel/characters/sys/characters.c`,
  `gam/zoxel/story/sys/dialogues.c`, `gam/zoxel/characters/sys/equipment.c`, `gam/zoxel/story/sys/quests.c`, `gam/zoxel/characters/sys/shapes.c`,
  `gam/zoxel/characters/tst/parts/_.c`, `gam/zoxel/characters/tst/parts/chicken_head.c`, `gam/zoxel/tst/realm_generate.c`,
  `src/actions/eve/give.c`, `src/items/tst/names.c`, `src/npcs/tst/npc_attacks.c`,
  `src/parts/ins/chest.c`, `src/parts/ins/chicken_head.c`, `src/parts/ins/clothes.c`, `src/parts/ins/head.c`,
  `src/parts/ins/limb.c`

## Tests
`src/names/tst/_.c`, headless:

- `names_generate`: 1000 seeds through `generate_name`, checks each seed gives the same name, names are 2 to 4 syllables
  long, start with a capital, are made of the syllable table, and more than half are distinct; a null buffer is refused;
  `generate_grim_name` is stable for a seed
- `names_system`: spawns an entity with `Seed` 4242 and `GenerateName`, waits for the system to name it, checks its
  `ZoxName` is what `generate_name(4242)` gives