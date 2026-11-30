# Ideas and next steps

## Fluffy

- **A cat cafe.** Requested by the kid this was built for: Fluffy should also
  have a home in a cat cafe, so you can move between places (home, the cat
  cafe, maybe more later). **Started:** the cafe and the travel button are
  in; the cafe is drawn in code until the art is generated (prompts in
  art/PROMPTS.md). Still to do: things that only happen at the cafe, like
  cake and milk on the menu, or other cats to visit.

## Hardware (next revision)

- **Charging fix.** It only charges if USB is plugged in before the battery
  is switched on. A small tweak on the board (a jumper wire or similar) might
  fix it. Untested; see the Charging section in the README.
- **USB sense wire.** Run VSYS (header P2 pin 2) through a divider into a
  spare ADC pin, so the firmware knows for sure when USB is plugged in
  instead of guessing from the battery voltage.
- **Buzzer,** so Fluffy can call for attention.
