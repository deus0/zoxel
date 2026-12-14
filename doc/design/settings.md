# Settings

## Frame rate

- VSync on: frames wait for the display, one each refresh
- VSync off, an fps of 0: the game runs as fast as it can, never waiting for the display
- an fps above 0: the game caps itself at it
- in VR there is no VSync off: the headset always paces frames to its display (OpenXR's frame wait), so the game asks
  for the display's highest refresh rate (120 on a Quest 3) and runs as fast as it can up to it; the VSync setting
  doesn't apply there
- a Refresh Rate slider (Video), its steps the display's own rates: on a desktop the screen's refresh rates (its
  display modes), in VR the headset's; by default the highest (120 on a Quest 3)
- with VSync off the game runs as fast as it can and the slider is disabled (later, maybe: any fps cap there, to save
  power)
