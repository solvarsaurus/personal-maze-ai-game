<h1 align="center">ASCII Maze</h1>

<p align="center">
  <b>A maze chase game served by an ESP32 and played in a phone browser, with a green CRT-terminal look.</b>
</p>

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

1. Open `ASCII_PACMAN.ino` in the Arduino IDE. The IDE asks to move it into a folder of the same name; accept.
2. Select your ESP32 board and upload.
3. On first boot the ESP32 opens a setup network called `ESP games`. Join it, pick your home WiFi in the page that opens, and enter its password. The ESP32 then restarts and joins your WiFi. The ESP32 needs a 2.4 GHz network.
4. Open `http://espcatgames.local` in a browser on the same network. If your network blocks mDNS, use the ESP32's IP address from your router.

## How to play

- Steer with the arrow buttons. Eat every dot to clear the level.
- A small dot is worth 10 points.
- A large dot is also worth 10 points and makes the chasers flee for 40 ticks. Catching a fleeing chaser is worth 200 points and sends it home.
- A chaser that touches you while it is not fleeing ends the game.
- One row near the middle is a tunnel: leave on one side and come back on the other.
- Each level is faster. The tick time is `max(60 ms, 150 ms - level x 15 ms)`.

## How the chasers decide

Every tick, each chaser looks at the open squares next to it and steps to the one closest to the player in a straight line. While the chasers flee, they step to the square farthest from the player. This is a greedy one-step rule, not a path search.

## The ESP32 side

| Route | What it does |
|-------|--------------|
| `GET /` | Serves the game page, stored in flash |
| `GET /api/highscore` | Returns `{"score": N}` |
| `/api/setscore?score=N` | Stores a new best score |

The best score is stored with the ESP32 `Preferences` library (namespace `pacman-data`, key `highscore`).

## Known issues

These were found in a code review and are being fixed:

- From level 2, every dot eaten starts a new level, because the dot count is not reset.
- The player can walk through a chaser, because contact is checked only after the chaser moves.
- The three chasers merge into one on the first tick.
- The large dot in the top-left corner is drawn black, so it cannot be seen.
- `/api/setscore` stores any value from anyone on the network, so a lower score can replace the best score.
- The page title and the splash screen still use the project's old name.

## Layout

```
ASCII_PACMAN.ino         the firmware, with the game page inside it
ASCII_PAC1-3.jpeg        screenshots
```
