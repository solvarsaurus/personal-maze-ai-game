<p align="center">
  <img src="docs/assets/logo.jpg" alt="Logo: the letter S with an ESP32 board, wires and an SSD" width="180">
</p>

<h1 align="center">ASCII Maze</h1>
<p align="center"><b>A maze chase game served by an ESP32 and played in a phone browser, with a green CRT-terminal look.</b></p>

<p align="center">
  <img alt="ESP32" src="https://img.shields.io/badge/board-ESP32-E7352C?logo=espressif&logoColor=white">
  <img alt="Arduino" src="https://img.shields.io/badge/framework-Arduino-00878F?logo=arduino&logoColor=white">
  <img alt="JavaScript" src="https://img.shields.io/badge/game-HTML5%20canvas-F7DF1E?logo=javascript&logoColor=black">
</p>

## What this is

The ESP32 joins your WiFi and serves one web page. The page holds the whole game: a 20 x 21 maze drawn on an HTML5 canvas, a player you steer with an on-screen D-pad, and three chasers that hunt you. The best score is kept in the ESP32's flash memory, so it survives a power cycle.

There is no app to install. Open the page on any phone or computer on the same network.

## Hardware and software

- Any ESP32 board (classic, S3 or C3) and a USB cable
- Arduino IDE or arduino-cli with the ESP32 core
- Library: [WiFiManager](https://github.com/tzapu/WiFiManager) by tzapu

## Set it up

1. Open `ASCII_maze/ASCII_maze.ino` in the Arduino IDE.
2. Select your ESP32 board and upload.
3. On first boot the ESP32 opens a setup network called `ESP games`. Join it, pick your home WiFi in the page that opens, and enter its password. The ESP32 then restarts and joins your WiFi. The ESP32 needs a 2.4 GHz network.
4. Open `http://espcatgames.local` in a browser on the same network. If your network blocks mDNS, use the ESP32's IP address from your router.

## How to play

- Steer with the arrow buttons. Eat every dot to clear the level.
- A small dot is worth 10 points.
- A large dot is also worth 10 points and makes the chasers flee for 40 ticks. Catching a fleeing chaser is worth 200 points and sends it home.
- A chaser that touches you while it is not fleeing ends the game.
- One row near the middle is a tunnel: leave on one side and come back on the other.
- Each level is faster. Level 1 ticks every 150 ms. From level 2 the tick time is `max(60 ms, 150 ms - level x 15 ms)`.

## How it works

```mermaid
flowchart TD
  subgraph Boot["ESP32 setup()"]
    A{"Saved WiFi?"} -- no --> B["Open setup network 'ESP games'"] --> C[Join WiFi]
    A -- yes --> C
    C --> D["mDNS espcatgames.local, web server on port 80"]
  end
  subgraph Page["Browser: game page"]
    F["GET /, press START"] --> G["resetLevel()"] --> H["GET /api/highscore"]
    G --> I["tick(): move the player one square"]
    I --> J{"Last dot eaten?"}
    J -- yes --> K["level + 1, faster, resetLevel()"] --> L
    J -- no --> L["Contact check, then each chaser steps and checks again"]
    L --> M{"Contact?"}
    M -- no --> N[Draw the frame]
    M -- yes --> O{"Power timer > 0?"}
    O -- yes --> P["+200, chaser goes home"] --> N
    O -- no --> Q[Game over] --> N
    N --> S{"Game over?"}
    S -- "no, wait tick time" --> I
    S -- yes --> T[Stop]
  end
  subgraph Store["ESP32 score store"]
    R["POST /api/setscore"] --> U{"Whole number >= 0?"}
    U -- no --> V[400]
    U -- yes --> W{"Higher than stored?"}
    W -- yes --> X[("NVS: highscore")] --> Y[204]
    W -- no --> Y
  end
  D -.-> F
  Q -.-> R
  X -.-> H
```

### How the chasers decide

Every tick, each chaser looks at the open squares next to it and steps to the one closest to the player in a straight line. While the chasers flee, they step to the square farthest from the player. This is a greedy one-step rule, not a path search. A chaser never steps onto a square that another chaser holds, and it turns back only at a dead end.

### The ESP32 side

| Route | What it does |
|-------|--------------|
| `GET /` | Serves the game page, stored in flash |
| `GET /api/highscore` | Returns `{"score": N}` |
| `POST /api/setscore?score=N` | Stores N if it is higher than the stored best. Returns 204, or 400 if N is missing, not a whole number, or negative |

The best score is stored with the ESP32 `Preferences` library (namespace `pacman-data`, key `highscore`). The namespace keeps its old name so that a stored best score survives an update.

## Tests

```
node test/game.test.js
```

The test needs Node 18 or later and no packages. It reads the game script out of the sketch and runs it with a stub page, canvas and network. It checks level clears, contact between the player and a chaser, that the chasers stay on separate squares, the draw colours, and that the sketch and this README use no third-party game names.

The test does not compile the firmware. The C++ part of `/api/setscore` is checked by reading the code.

The firmware compiles with no warnings in the sketch for ESP32, ESP32-C3 and ESP32-S3 (arduino-cli 1.6.0, ESP32 core 4.0.0, WiFiManager 2.0.17).

## Known issues

- `/api/setscore` has no authentication. Anyone on the network can send a higher score. A lower score is refused.
- The fixed firmware compiles, but it has not been run on a board since the fixes.

## Layout

```
ASCII_maze/ASCII_maze.ino   the firmware, with the game page inside it
test/game.test.js           game logic test
ASCII_PAC1-3.jpeg           screenshots (taken before the rename, so they show the old title)
```

## License

MIT. See [LICENSE](LICENSE).
