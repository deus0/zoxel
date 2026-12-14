# Settings

## Frame rate

- VSync on: frames wait for the display, one each refresh
- VSync off, an fps of 0: the game runs as fast as it can, never waiting for the display
- an fps above 0: the game caps itself at it
- in VR there is no VSync off: the headset always paces frames to its display (OpenXR's frame wait), so the game asks
  for the display's highest refresh rate (120 on a Quest 3) and runs as fast as it can up to it; the VSync setting
  doesn't apply there
- a Target FPS slider (Video) in set steps: 0 (as fast as it can), 30, 60, 72, 90, 120, 144, 240; in VR it picks the
  headset's refresh rate, the highest it offers at or under the target; by default its highest (120 on a Quest 3)
