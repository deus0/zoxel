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

## VR

- Camera Outlines, Bloom, Tonemap and HDR work in VR as on the desktop, the same defaults, the player can turn them
  off. A headset's display is sdr: HDR there keeps the view's colours past white for the tonemap and bloom

- no height setting: the wearer's height is measured from the floor each session and after a view reset
  (doc/design/vr.md); only VR's input choices (Stick Select) are settings
