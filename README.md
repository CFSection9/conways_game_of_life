# Conway's Game of Life

A GPU-accelerated Conway's Game of Life simulation using Raylib and GLSL shaders.

## Features

- **512x512 grid** with shader-based computation
- **Zoom & Pan** — scroll to zoom, middle-click drag to pan
- **Draw & Erase** — left-click to draw, right-click to erase
- **Speed control** — adjustable simulation speed
- **Pause/Resume** — freeze the simulation to edit cells

## Dependencies

- [Raylib](https://www.raylib.com/)
- [Meson](https://mesonbuild.com/) build system
- C++23 compatible compiler

## Build

```bash
meson setup build
meson compile -C build
```

## Run

```bash
./build/conways_game_of_life
```

## Controls

| Key/Mouse | Action |
|-----------|--------|
| `SPACE` | Pause / Resume |
| `R` | Randomize grid |
| `C` | Clear grid |
| `H` | Reset view |
| `UP / DOWN` | Speed up / down |
| `Scroll` | Zoom in / out |
| `Middle Mouse` | Pan |
| `Left Click` | Draw cells |
| `Right Click` | Erase cells |

## License

MIT
