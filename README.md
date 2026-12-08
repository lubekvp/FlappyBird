# Flappy Bird (C++)

A faithful, self-contained Flappy Bird clone written in modern C++20 with handcrafted pixel art, parallax scrolling backgrounds, day/night themes, 3 bird colors, medals, persistent high scores, and procedurally synthesized retro sound effects.

No `-dev` header packages or external asset files are required — it compiles directly with `g++` and loads the system's `libSDL2-2.0.so.0` at runtime.

## Build & Run

```bash
make
./flappy_bird
```

To run the built-in physics & gameplay self-tests:

```bash
make test
```

## Controls

| Key / Input | Action |
| --- | --- |
| `Space` / `Up` / `W` / `Left Click` | Flap / Start / Play Again |
| `R` | Instant restart |
| `P` | Pause / Resume |
| `C` | Cycle bird color (Yellow / Blue / Red) |
| `T` | Toggle Day / Night sky |
| `M` | Mute / Unmute sound effects |
| `Esc` | Quit |

## Features

- Classic `288x512` crisp pixel-art canvas scaled cleanly to a resizable desktop window
- Authentic Flappy Bird physics, pitch rotation, forgiving circular hitbox, and hit flash/shake
- 3 animated wing-flap frames and 3 bird palettes
- Parallax scrolling clouds, city skyline, bushes, and chevron ground
- Procedural 44.1 kHz retro SFX synthesizer (flap, point chime, smack, fall whistle, swoosh)
- Game Over scoreboard with animated score roll-up, persistent Best score (`~/.flappy_bird_highscore`), NEW badge, and sparkling medals (Bronze 10+, Silver 20+, Gold 30+, Platinum 40+)
