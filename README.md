Evie is an incident light meter for film photography.

![Light](img/meterlight.png)![Dark](img/meterdark.png)

## Hardware

- M5Stack Cardputer
- Dlight Unit - Ambient Light Sensor (BH1750FVI-TR) light sensor on Grove Port A

## Controls

| Key | Action |
|-----|--------|
| `↑` | Adjust parameter up |
| `↓` | Adjust parameter down |
| `Enter/g0` | Take reading (hold for continuous) |
| `S` | Shutter priority mode |
| `A` | Aperture priority mode |
| `I` tap | Cycle ISO |
| `I` hold + `↑`/`↓` | Adjust ISO up/down |
| `E` | Toggle EV scale |
| `Alt` | Toggle theme |


## Build

Requires [PlatformIO](https://platformio.org/).

```
pio run
```

Flash to device:

```
pio run -t upload
```

## Project Structure

```
src/
  main.cpp        Entry point and main loop
  config.h        Feature flags (sensor, GPIO0, screenshots)
  state.h/cpp     Application state and exposure tables
  exposure.h/cpp  Sensor reading and exposure calculation
  input.h/cpp     Keyboard and GPIO input handling
  ui.h/cpp        Display rendering
  glyphs.h/cpp    Custom bitmap glyph renderer
  glyph_data.h    Glyph definitions
  icons.h         Battery and UI icons
  persist.h/cpp   NVS flash persistence
```