# MIDI Pedal Controller with Arduino

A USB MIDI foot controller for guitar amp simulator plugins (built for Neural DSP plugins). Six footswitches switch between four amp presets and turn effects on and off, and a small OLED screen shows the active amp and effects. I use it on stage.

The board shows up on the computer as a class-compliant USB MIDI device, so no driver is needed: the plugin's MIDI learn picks up the messages directly.

## Features

- **4 amp presets** selected with Program Change messages
- **Per-amp effect states:** each amp remembers its own drive, chorus/wah and boost/delay state, and those states are sent again when you come back to that amp
- **Press the active amp's switch again** to toggle its boost/delay
- **Auto-wah:** a 128-step sine lookup table sweeps a wah CC every 12–15 ms while the effect is on, so the wah moves without an expression pedal
- **OLED status screen:** amp name in large type, with markers for the active effects
- **Stage-proofing:**
  - 40 ms software debounce on every switch
  - I2C timeout (`Wire.setWireTimeout`), so a noisy display line can't freeze the controller
  - The screen is redrawn every 2 seconds in case electrical noise corrupts it

## Hardware

| Part | Notes |
| --- | --- |
| ATmega32U4 board (Arduino Leonardo / Pro Micro) | Needs native USB for the `MIDIUSB` library |
| SSD1306 128×32 OLED | I2C |
| 6 momentary footswitches | Pins 4–9, wired to GND (internal pull-ups) |

## MIDI map

| Switch | Pin | Message |
| --- | --- | --- |
| Drive on/off (active amp) | 4 | CC 21 / 23 / 25 / 27 |
| Chorus or wah on/off (active amp) | 5 | CC 20 / 22 / 24 / 26 |
| Amp 4 | 6 | PC 3, boost CC 43 (wah toggle CC 50) |
| Amp 2 | 7 | PC 1, boost CC 42 |
| Amp 3 | 8 | PC 2, boost CC 41 |
| Amp 1 | 9 | PC 0, boost CC 40 |
| Auto-wah position | — | CC 51 |

All messages go out on MIDI channel 1.

## Sketches

| Folder / file | What it is |
| --- | --- |
| `ENFEST '26 Sahne/` | Version used live at ENFEST '26. Starts with all effects off. |
| `Midi Controller/` | Earlier version with different default effect states and wah curve |
| `Made_For_Neural_Dsp_Plugins.ino` | First version: amp switching and effects, no wah |

## Build

1. Install the **MIDIUSB** and **U8g2** libraries from the Arduino Library Manager.
2. Open one of the sketches, select your ATmega32U4 board and upload.
3. In the plugin, use MIDI learn to bind each control to the CC numbers above.

## Related

- [Monitor-for-Custom-MIDI-Configuration](https://github.com/gwkalp/Monitor-for-Custom-MIDI-Configuration): a large stage screen that listens to this pedal and shows the active amp and effects
