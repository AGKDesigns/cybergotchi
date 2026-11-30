# Tamagotchi

A neon pocket pet on a Waveshare ESP32-S3-Touch-LCD-1.28 (round 240x240 touch screen),
with a 300 mAh LiPo and a slide switch, in a 3D printed case.

- `neon/` - the firmware: Fluffy the cat, clock, and (for now) a system HUD and a tilt game
- `battery_test/` - battery and charging test sketch
- `tools/flash.sh` - build, flash and set the clock over USB

The case is parametric OpenSCAD and currently lives in the Forge repo
(`models/tamagotchi`).

## Building

```
brew install arduino-cli
arduino-cli core install esp32:esp32        # with the Espressif board index added
arduino-cli lib install "GFX Library for Arduino"
cp neon/secrets.example.h neon/secrets.h    # add WiFi for the clock
tools/flash.sh
```

## Charging

Plug in USB, **then switch off and on again**. The CHARGING popup confirms it.

If USB is plugged in while the board is already running on battery, it does
not charge (tested with a Mac USB-C port and a plain USB-A wall charger: the
battery voltage does not move). The charger only starts when USB power is
there before the battery is connected. Switched off, the board runs from USB
and the battery is not charged at all (the switch is in the battery lead).

To fix in the next hardware revision: find why the charger stays off when USB
arrives with the battery already connected (Waveshare schematic), and add a
USB-present sense line to a spare GPIO so the firmware can tell for certain.
