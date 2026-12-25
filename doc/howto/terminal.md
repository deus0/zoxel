# In-game terminal

While playing or paused, open the terminal with the backquote key (`` ` ``). It captures text input and releases the mouse. Press backquote or
Escape to close it; closing restores the previous mouse-lock state.

In XR (3D huds) it opens as a window ahead of the head, typed into the same way (the focused field, Enter submits).
Its drag-resize grip is 2D only.

## Commands

Commands start with `/`:

```text
/help
/set fog 0.3
/toggle grass-animation
```

- `/help` lists the commands available in the current build.
- `/set <setting> <value>` changes a named setting, with its normal bounds checked.
- `/toggle <setting>` switches a boolean setting.
- `/give skill me <skill>`, `/give item me <item> [count]` give the player's character a realm skill or item
  (`play_dead`: `_` for a space), as play gives them ([skills.md](../modules/skills.md)).
- `/summon <kind> [count]` spawns up to 8 of a realm character (`villager`, `slime`) in a row ahead of the player.
- `/pal` lists the player's pals, `/pal <number>` summons one or calls it in, `/pal all` all of them
  ([pals.md](../modules/pals.md)).

## Developer panels

Debug settings such as gizmos are available from the in-game terminal through `/set`, `/toggle`, and the developer panels.

These commands toggle developer panels:

```text
/show-tests
/test <name>
/gizmos
/overlays
/cheats
/manual-tests
```

`/show-tests` opens the visual-test browser. `/test <name>` runs one named visual test directly. The others open the
corresponding gizmo, overlay, cheat, or manual-test panel; entering the same command again closes it.

They are available in release builds for hidden developer testing. Release `/help` omits them; debug `/help` lists them.
Their old direct keyboard shortcuts are not used.

## History and resizing

Use Up and Down to scroll through the terminal's output. Drag its bottom grip to resize it; the log remains clipped to
the panel above the input field.
