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
