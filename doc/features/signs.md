# Signs

A board with words on it, stood on the ground on a stick or hung flat on a block's side. The player rewords it, and
each town house has one by its door with the house's name.

## The block

- Two blocks, `BlockSign` (on its stick) and `BlockSignMounted` (hung), one item. The first links the second as what
  it's placed as on a side (`BlockSideLink`). `item_place_plan` picks by the face the player aims at: on top it
  stands facing its placer, on a side it hangs facing out, under a ceiling it isn't placed.
- Walked through, light passes. A standing one goes when its ground does. A hung one stays when its wall is dug, as a
  table does without its floor. Both drop the same item.
- A game's look is its own: [gam/zoxel/blocks/ins/sign.c](../../gam/zoxel/blocks/ins/sign.c) has both models. Each
  block's `SignBoardPosition` and `SignBoardSize` say where on its model the words go, its `FontFillColor` their ink.

## Its words

- In its voxel's block data, after the byte for its turn (`get_block_data_words`, `set_block_data_words`), so they save
  with their chunk and go when it's dug. 60 characters at most (`sign_words_max`). Setting its data as a single byte
  (`set_block_data`) would drop them.
- Drawn by `sign_draw` when its block vox spawns: one 3D text on a canvas laid on the board, wrapped at the biggest font
  that fits (`sign_text_fit`). It goes with the vox, hides behind walls and fades out from 12 to 16 metres.

## Rewording

- The alternative trigger on it (`block_use`) opens a window with its words in a text field, focused so typing starts
  and a touch or headset keyboard comes up. Enter or "Write" keeps them (`sign_reword`: the data, the text, the chunk
  saved). The close button, a gamepad's B, walking off or dying leaves them.
- Escape or B first leaves the field, then closes the window, as in the new realm menu.
- The player is held still meanwhile, as with a chest ([block_window.c](../../src/vodes/fun/block_window.c)).

## Houses

`spawn_home` names each home from its seed (`ZoxName`). `build_home_sign` hangs the sign a block beside the door at
eye height, the name on it.

## Not yet

- Rooms: an edit sends a voxel and one byte, so others see a placed sign blank and a rewording stays on the machine
  that wrote it.
- Homes named after who lives there

## Tests

| test | checks |
|---|---|
| `sign_place` | which sign each face gives and its turn, its words kept beside another and through a save, gone once dug |
| `sign_words` | words fit their board, lie on it, change when reworded and go with it |
| `sign_use` | a player rewords one, then leaves one as it was |
| `home_signs` | every home has one sign by its door, with its name |
