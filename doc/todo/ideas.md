# Ideas
New ideas, whimsy, the future: features to do, by module. The near queue is in [next.md](next.md).

## New
New modules and features, each its own module.

## Quadpeds
- A four legged skeleton and a wolf npc: new body parts and animations, a head generated differently to the
  humanoid ones, a tail (more bones per part later, the same simple methods for now); polish the blueprint system
  body parts use

## Turrets
- Placeable items, like a minivox, of two entities: a base vox model and a cannon model
- The cannon aims at nearby targets and shoots projectiles; instanced rendering

## Crafting
- Crafting with slots: an output slot to pick up from only, its item updated as the other slots change, matched to
  recipe data

## Pets
- Mr penguin: a penguin module, a penguin on the taskbar, a render scene of him with 3 buttons to change his hat

## Genetics
- DNA per unique npc (an array of bytes), linked in its body parts too: its seed, so all its parts use it
- A population per region, with data for its whole count
- Npcs breed, crossing their dna for their kids

## Affection
- Npcs have affection or hostility for others: it shifts clan alignment and raises the chance of breeding

## Whimsy
- An "unknown" debuff: the npc shifts between resolutions
- An npc from the void dimension: its death animation lowers its resolution
- An npc that dies when you talk to it (a death node in dialogue)
- Cracked bricks: a weaker brick, 1 in 8 of a wall's
- Two windows dragged at once with two fingers
- A mushroom thrown on the ground that does disease damage to the npc it hits
- Jingles: a few sounds in sequence, spawned from events like sounds (a new ui opening..)
- Stress test mode: a slime that multiplies and dies fast

## Future
Bigger ideas for later.
- From the Unity version's list, not built yet: chests as storage (placed by a player, saved contents), shields, planets, merchant npcs, monsters
  respawning, a more animated main menu

## Alien Languages
- npcs speak their own languages, not english, for the alien world feeling (like Hyper Light Drifter)
	- the dialogue box is a translator, what they say is translated, not spoken
	- major cities speak a common tongue, the wilds their own languages
- each language its own sounds: a set of phonemes, syllable shapes and rhythm
	- voices already babble syllables (sounds/bop/voice.c, dialogues/fun/voice.c)
	- a language could pick which consonants and vowels it uses, and how syllables are built (cv, cvc, ccv)
	- the babble would follow the language, not the english letters
- the translator could be imperfect: untranslated words shown in glyphs, learning a language translates more

## Multi Chunk Models
- if models grow past what a frame can mesh (a depth 5 mesh is ~5ms): models split into chunks, like Teardown
	- cap a model chunk at depth 4 (16^3), bigger models are several chunks
	- each chunk meshes on its own, so the mesh budget splits a model across frames
	- an edit only rebuilds its chunk, how chunked voxel engines keep rebuilds small
	- bones / skeleton meshes per chunk, lods per chunk

## Zixel
- A tilemap (chunks2): a mesh from its solid tiles, textured
- Smooth terrain meshes by 2D marching squares
- Grass painted over soils
- A simple main menu: play and exit
- The start cube only in zoxel (spawned from its boot event)
