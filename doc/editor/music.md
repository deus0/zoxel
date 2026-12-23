# Music editor

A song as a piano roll, in a tab over the game view ([tabs](../modules/uis.md#docks)). A viewer for now: it plays the
song and shows what sounds.

![a realm's song playing](img/music.png)

## Opening one

The inspector's **open music** row, on a music or a note of one. Each song has its own tab, opening it again picks the
tab it has. The x closes it, the **Scene** tab shows the game.

## Its header

- play, which turns to pause while it plays, and stop, which goes back to the start
- the song: its realm's [style](../modules/audio.md#styles) and how many notes
- its instruments in the colours of their notes
- the time, of its length

It plays in place of the game's music. That waits where it was and goes on when the tab closes. A tab on the song the
game is playing pauses and stops that one.

## The roll

- the keyboard down the left names the notes, a C's name stays at any zoom
- each note is a bar from its start, as long as it's held, a line down the roll every 8 steps
- the wheel zooms, right drag pans
- a line moves with the song and the notes sounding light up. Past the edge the roll turns to the next page

## How it works

[ins/music.c](../../src/editor/ins/music.c) spawns its parts, [sys/music.c](../../src/editor/sys/music.c) keeps them as
the song is, each frame. It has no player of its own: it reads the music's `MusicTime` and `MusicEnabled`, and plays it
with `music_solo` ([audio](../modules/audio.md#playing-one-alone)).

- `MusicEditorView` is what it was last drawn at (the song, size, scroll and zoom). It draws again when one changes
- Only notes in view have a bar (`MusicRollNote`, linked to its note)
- A bar's colour is the editor's accent, its hue turned evenly round the song's instruments

Test: `music_editor`. To look at a realm's: `bash bsh/tool.sh view_music 7` ([tools](../engine/tools.md)).
