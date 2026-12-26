# Matopeli 🐍

**A retro-inspired Snake game built from scratch in C using SDL3.**

Matopeli is an experimental arcade game focused on low-level graphics programming, software rendering and understanding how a game engine works beneath the surface.

Instead of relying on GPU rendering or a high-level game framework, Matopeli uses a custom CPU-side framebuffer to draw game graphics pixel by pixel. SDL3 handles window management, input, audio integration and presenting the finished framebuffer through its software renderer.

![alt text](image-1.png)

## ✨ Features

- Classic Snake gameplay with grid-based movement.
- Keyboard controls using arrow keys and WASD.
- Food collection, snake growth and collision detection.
- Score tracking and persistent high scores.
- Main menu, pause, game-over and victory states.
- Increasing difficulty as the score grows.
- Smooth movement interpolation.
- Particle effects.
- Pulsating food animation.
- Procedural animated background.
- Screen shake and death burst effects.
- Custom bitmap font rendered directly into the framebuffer.
- CRT-inspired visual effects, including scanlines, vignette and dithering.

## 🎮 Screenshots

*Screenshots coming soon.*

## 🛠️ Technology Stack

| Technology | Purpose |
|---|---|
| C | Core game implementation |
| SDL3 | Window, input and rendering presentation |
| GCC | Compilation |
| pkg-config | SDL3 compiler and linker flags |
| Math library | Animation and procedural effects |

## 🖥️ Rendering Architecture

One of the main goals of Matopeli is to explore software rendering.

The game does not depend on GPU acceleration for its rendering pipeline. Instead, it maintains a custom CPU framebuffer and draws pixels directly into memory.

### Rendering pipeline

```text
          Game Logic
              |
              v
       CPU Framebuffer
              |
       +------+------+
       |             |
       v             v
   Game Graphics   Bitmap Font
       |             |
       +------+------+
              |
              v
       Post-processing
              |
       +------+------+
       |             |
       v             v
    Scanlines     Vignette
       |             |
       +------+------+
              |
              v
        CRT Effects
              |
              v
       SDL3 Streaming
           Texture
              |
              v
      SDL3 Software
          Renderer
              |
              v
           Display
```

### Custom framebuffer

The game uses a 320 × 325 pixel CPU framebuffer, scaled to a 640 × 650 window.

Graphics operations are implemented manually, including:

- Pixel drawing.
- Rectangle rasterization.
- Alpha blending.
- Line drawing.
- Bitmap font rendering.
- Pixel-level post-processing.

SDL3 is configured explicitly to use the software renderer.

```c
SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
SDL_SetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0");

renderer = SDL_CreateRenderer(window, "software");
```

The final framebuffer is uploaded to an SDL streaming texture and presented using the software renderer.

## 🎯 Controls

| Key | Action |
|---|---|
| ↑ / W | Move up |
| ↓ / S | Move down |
| ← / A | Move left |
| → / D | Move right |
| SPACE | Pause / Resume |
| R | Restart |
| ESC | Exit / Return to menu |

*Controls may vary slightly depending on the current game state.*

## 📦 Requirements

- Linux (developed on Ubuntu 24.04).
- GCC.
- SDL3 development libraries.
- pkg-config.
- Standard C math library.

## 🚀 Installation

### 1. Install dependencies

On Ubuntu:

```bash
sudo apt update
sudo apt install build-essential pkg-config libsdl3-dev
```

### 2. Clone the repository

```bash
git clone https://github.com/YOUR_USERNAME/Matopeli.git
cd Matopeli
```

Replace `YOUR_USERNAME` with your GitHub username.

### 3. Compile

```bash
gcc main.c -o matopeli \
    $(pkg-config --cflags --libs sdl3) \
    -Wall -Wextra -O2 -lm
```

### 4. Run

```bash
./matopeli
```

## 📁 Project Structure

```text
Matopeli/
├── main.c
├── matopeli_highscore.txt
├── README.md
└── .gitignore
```

The project currently keeps its implementation relatively compact to make the rendering pipeline and game logic easier to study.

## 🧠 Learning Objectives

Matopeli is also a practical exploration of fundamental game-development concepts:

- Game loops and fixed-timestep simulation.
- Input handling and state management.
- Grid-based movement and collision detection.
- CPU framebuffer manipulation.
- Pixel rasterization and alpha blending.
- Texture streaming and software rendering.
- Animation interpolation.
- Particle systems and procedural effects.
- CRT-inspired image processing.
- Persistent game data.

## 🗺️ Development Roadmap

- [x] Core Snake gameplay.
- [x] Game states and arcade-style interface.
- [x] Smooth movement interpolation.
- [x] Particle effects and persistent high scores.
- [x