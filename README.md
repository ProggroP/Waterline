# Waterline

*A huge hour and a water level for the minutes: readable at a glance, even without glasses.*

<img src="screenshots/shot_gabbro_ocean.png" alt="Gabbro"> <img src="screenshots/shot_emery_sunset.png" alt="Emery">

A Pebble watchface (v1.0.0) for Pebble Time 2 (emery) and Pebble Round 2 (gabbro).

The hour fills the screen as one big number. The minutes are a water level:
twelve horizontal lines split the face into 5-minute bands, and the black from
the top pushes the colour down to the current minute. Thick lines mark :15,
:30 and :45. At 10:38 the colour starts just above the :45 line.

## Features

- Hour as a huge, anti-aliased number (Rubik Bold, rendered to bitmaps).
- Minute level with thin 5-minute and thick 15-minute lines.
- 11 colour themes plus custom colours.
- Date, today's steps and five battery dots at the edges, each optional.
- 12 or 24 hour format follows the watch setting.

## Settings

- **Colour theme** - Ocean, Lagoon, Forest, Mint, Ember, Amber, Sunset,
  Violet, Rose, Lime, Graphite or Custom.
- **Custom colours** - level colour, lines on black and on the level colour,
  hour, small text. Only shown for the theme Custom.
- **Show** - date, steps today, battery dots.

## Digits

The digits are 2-bit palette PNGs with four alpha levels
(`resources/images/digit_N~round.png` / `~rect.png`). The watchface recolours
the palette at runtime, so the edges stay smooth in every theme. Regenerate
them with

```
python tools/make_digits.py path/to/Rubik-Bold.ttf
```

Rubik is licensed under the SIL Open Font License 1.1.

## Building

Requires the [Pebble SDK](https://developer.repebble.com/sdk/).

```
pebble build
pebble install --emulator gabbro
```

## Status

1.0.0, tested in the emulator on gabbro and emery. Not yet checked on a real
watch: step count (`health` capability) and the Clay page hiding the custom
colours unless the theme is Custom.

## License

MIT
