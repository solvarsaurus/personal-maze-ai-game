#include <WiFi.h>
#include <WebServer.h>
#include <WiFiManager.h>
#include <ESPmDNS.h>
#include <Preferences.h>

WebServer server(80);
WiFiManager wm;
Preferences preferences;

const char* hostPage PROGMEM = R"=====(
<!DOCTYPE html><html><head><meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
<title>ASCII MAZE</title>
<style>
  :root { --p-green: #33ff00; --p-bg: #050505; }
  body { background: var(--p-bg); color: var(--p-green); font-family: 'Courier New', monospace; text-align: center; margin: 0; overflow: hidden; }
  .crt::after { content: " "; display: block; position: fixed; top: 0; left: 0; bottom: 0; right: 0; background: linear-gradient(rgba(18, 16, 16, 0) 50%, rgba(0, 0, 0, 0.15) 50%), linear-gradient(90deg, rgba(255, 0, 0, 0.05), rgba(0, 255, 0, 0.02), rgba(0, 0, 255, 0.05)); z-index: 10; background-size: 100% 3px, 3px 100%; pointer-events: none; }
  .screen-border { border: 12px solid #1a1a1a; border-radius: 20px; display: inline-block; padding: 5px; background: #000; box-shadow: 0 0 40px #33ff0022; margin-top: 10px; }
  #gameCanvas { background: #000; image-rendering: pixelated; width: 300px; height: 350px; }
  .btn { width: 70px; height: 70px; background: #111; border: 2px solid var(--p-green); color: var(--p-green); font-size: 24px; border-radius: 50%; cursor: pointer; outline: none; }
  .btn:active { background: var(--p-green); color: #000; }
  .blink { animation: blinker 1s linear infinite; }
  @keyframes blinker { 50% { opacity: 0; } }
  .hidden { display: none; }
</style></head><body class="crt">

<div id="splash-view">
  <pre style="font-size: 10px; line-height: 9px; margin-top: 50px;">
   .-------------------------------------------.
   |        __  __    _     _____ _____        |
   |       |  \/  |  / \   |__  /| ____|       |
   |       | |\/| | / _ \    / / |  _|         |
   |       | |  | |/ ___ \  / /_ | |___        |
   |       |_|  |_/_/   \_\/____||_____|       |
   |                                           |
   '-------------------------------------------'
  </pre>
  <pre style="font-size: 12px; color: #33ff00;">
      .--.   .--.   .--.
     | o  | | o  | | o  |
     |    | |    | |    |
      '--'   '--'   '--'
  </pre>
  <h2 class="blink" style="margin-top: 30px;">[ PRESS START ]</h2>
  <button class="btn" style="width: 150px; border-radius: 10px;" onclick="startGame()">START</button>
</div>

<div id="game-view" class="hidden">
  <div style="font-size: 8px; line-height: 7px; margin-top: 10px; white-space: pre;">
   [MAZE-OS v1.6] [LEVEL: <span id="lvlNum">1</span>] [espcatgames.local]
  </div>
  <div class="screen-border"><canvas id="gameCanvas" width="200" height="210"></canvas></div>
  <div id="statusMsg" style="font-weight:bold; margin-top:5px;">SCORE: 0 | BEST: ---</div>
  <div style="display: grid; grid-template-columns: repeat(3, 75px); gap: 10px; justify-content: center; margin-top: 15px;">
    <div></div><button class="btn" onmousedown="it(38)">▲</button><div></div>
    <button class="btn" onmousedown="it(37)">◀</button>
    <button class="btn" onclick="location.reload()" style="font-size:12px">EXIT</button>
    <button class="btn" onmousedown="it(39)">▶</button>
    <div></div><button class="btn" onmousedown="it(40)">▼</button><div></div>
  </div>
</div>

<script>
  const canvas = document.getElementById('gameCanvas');
  const ctx = canvas.getContext('2d');
  const ts = 10, GREEN = '#33ff00';

  const mazeTemplate = [
    [1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1],
    [1,3,2,2,2,2,2,2,2,1,1,2,2,2,2,2,2,2,3,1],
    [1,2,1,1,2,1,1,1,2,1,1,2,1,1,1,2,1,1,2,1],
    [1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1],
    [1,2,1,1,2,1,2,1,1,1,1,1,1,2,1,2,1,1,2,1],
    [1,2,2,2,2,1,2,2,2,1,1,2,2,2,1,2,2,2,2,1],
    [1,1,1,1,2,1,1,1,0,1,1,0,1,1,1,2,1,1,1,1],
    [1,1,1,1,2,1,0,0,0,0,0,0,0,0,1,2,1,1,1,1],
    [1,1,1,1,2,1,0,1,1,0,0,1,1,0,1,2,1,1,1,1],
    [0,0,0,0,2,0,0,1,0,0,0,0,1,0,0,2,0,0,0,0],
    [1,1,1,1,2,1,0,1,1,1,1,1,1,0,1,2,1,1,1,1],
    [1,1,1,1,2,1,0,0,0,0,0,0,0,0,1,2,1,1,1,1],
    [1,1,1,1,2,1,0,1,1,1,1,1,1,0,1,2,1,1,1,1],
    [1,2,2,2,2,2,2,2,2,1,1,2,2,2,2,2,2,2,2,1],
    [1,2,1,1,2,1,1,1,2,1,1,2,1,1,1,2,1,1,2,1],
    [1,2,2,1,2,2,2,2,2,0,0,2,2,2,2,2,1,2,2,1],
    [1,1,2,1,2,1,2,1,1,1,1,1,1,2,1,2,1,2,1,1],
    [1,2,2,2,2,1,2,2,2,1,1,2,2,2,1,2,2,2,2,1],
    [1,2,1,1,1,1,1,1,2,1,1,2,1,1,1,1,1,1,2,1],
    [1,3,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,3,1],
    [1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1]
  ];
  const H = mazeTemplate.length, W = mazeTemplate[0].length;
  const SPAWN = { player: { x: 10, y: 15 }, ghosts: [{ x: 9, y: 8 }, { x: 8, y: 9 }, { x: 10, y: 9 }] };
  const STEP = { 37: [-1, 0], 38: [0, -1], 39: [1, 0], 40: [0, 1] };

  let score = 0, highScore = 0, level = 1, gameSpeed = 150, gameOver = false, mouthFrame = 0;
  let maze, player, ghosts, pelletsRemaining, powerTimer;

  function resetLevel() {
    maze = mazeTemplate.map(row => row.slice());
    player = { ...SPAWN.player, curDir: null };
    ghosts = SPAWN.ghosts.map(g => ({ ...g }));
    pelletsRemaining = maze.flat().filter(v => v === 2 || v === 3).length;
    powerTimer = 0;
  }

  function startGame() {
    document.getElementById('splash-view').classList.add('hidden');
    document.getElementById('game-view').classList.remove('hidden');
    resetLevel();
    fetch('/api/highscore').then(r => r.json()).then(d => { highScore = d.score; updateStatus(); });
    tick();
  }

  function tick() {
    update();
    draw();
    if (!gameOver) setTimeout(() => requestAnimationFrame(tick), gameSpeed);
  }

  function updateStatus() {
    document.getElementById('statusMsg').innerText = gameOver ? "KERNEL PANIC: CAUGHT" : `SCORE: ${score} | BEST: ${highScore}`;
  }

  const wrap = (x, y) => ({ x: (x + W) % W, y: (y + H) % H });
  const same = (a, b) => a && b && a.x === b.x && a.y === b.y;

  function update() {
    if (gameOver) return;
    if (powerTimer > 0) powerTimer--;

    const [dx, dy] = STEP[player.curDir] || [0, 0];
    const t = wrap(player.x + dx, player.y + dy);
    if (maze[t.y][t.x] !== 1) {
      player.x = t.x; player.y = t.y;
      const cell = maze[t.y][t.x];
      if (cell === 2 || cell === 3) {
        if (cell === 3) powerTimer = 40;
        maze[t.y][t.x] = 0; score += 10; pelletsRemaining--;
        if (pelletsRemaining === 0) {
          level++;
          document.getElementById('lvlNum').innerText = level;
          gameSpeed = Math.max(60, 150 - (level * 15));
          resetLevel();
        }
        updateStatus();
      }
    }

    ghosts.forEach(handleContact);   // the player stepped onto a chaser
    ghosts.forEach((g, i) => { moveGhost(g); handleContact(g, i); });
  }

  // Greedy one-step rule. A chaser never steps onto another chaser and only reverses at a dead end.
  function moveGhost(g) {
    if (gameOver) return;
    const free = t => maze[t.y][t.x] !== 1 && !ghosts.some(o => same(o, t));
    let opts = Object.values(STEP).map(([dx, dy]) => wrap(g.x + dx, g.y + dy)).filter(free);
    const ahead = opts.filter(t => !same(t, g.prev));
    if (ahead.length) opts = ahead;
    const dist = t => Math.hypot(t.x - player.x, t.y - player.y);
    const sign = powerTimer > 0 ? -1 : 1;
    opts.sort((a, b) => sign * (dist(a) - dist(b)));
    if (opts[0]) { g.prev = { x: g.x, y: g.y }; g.x = opts[0].x; g.y = opts[0].y; }
  }

  function handleContact(g, i) {
    if (gameOver || !same(g, player)) return;
    if (powerTimer > 0) {
      Object.assign(g, SPAWN.ghosts[i], { prev: null });
      score += 200;
    } else {
      gameOver = true;
      fetch('/api/setscore?score=' + score, { method: 'POST' });   // the ESP32 keeps the max
    }
    updateStatus();
  }

  function draw() {
    ctx.fillStyle = "#000"; ctx.fillRect(0, 0, canvas.width, canvas.height);
    ctx.fillStyle = GREEN; ctx.strokeStyle = GREEN; ctx.lineWidth = 3;
    for (let r = 0; r < H; r++) {
      for (let c = 0; c < W; c++) {
        if (maze[r][c] === 1) ctx.strokeRect(c*ts, r*ts, ts, ts);
        else if (maze[r][c] === 2) ctx.fillRect(c*ts+4, r*ts+4, 2, 2);
        else if (maze[r][c] === 3) { ctx.beginPath(); ctx.arc(c*ts+5, r*ts+5, 3, 0, 2*Math.PI); ctx.fill(); }
      }
    }
    ctx.beginPath(); ctx.arc(player.x*ts+5, player.y*ts+5, 4, 0, 2*Math.PI); ctx.fill();
    let mouthAngle = Math.abs(Math.sin(mouthFrame * 0.1)) * 0.4;
    ctx.fillStyle = "#000"; ctx.beginPath(); ctx.moveTo(player.x*ts+5, player.y*ts+5);
    ctx.arc(player.x*ts+5, player.y*ts+5, 4, mouthAngle, 2*Math.PI - mouthAngle); ctx.fill();
    mouthFrame++;
    ctx.lineWidth = (powerTimer > 0 ? 1 : 3);
    ghosts.forEach(g => { ctx.beginPath(); ctx.arc(g.x*ts+5, g.y*ts+5, 4, 0, 2*Math.PI); ctx.stroke(); });
  }
  function it(k) { player.curDir = k; }
</script></body></html>)=====";

void setup() {
  Serial.begin(115200);
  wm.autoConnect("ESP games");
  MDNS.begin("espcatgames");
  preferences.begin("pacman-data", false);  // old namespace name, kept so stored best scores survive
  server.on("/", []() { server.send_P(200, "text/html", hostPage); });
  server.on("/api/highscore", []() { server.send(200, "application/json", "{\"score\":" + String(preferences.getInt("highscore", 0)) + "}"); });
  server.on("/api/setscore", HTTP_POST, []() {
    String arg = server.arg("score");
    int32_t s = arg.toInt();
    if (s < 0 || String(s) != arg) { server.send(400); return; }  // missing, not a number, or negative
    if (s > preferences.getInt("highscore", 0)) preferences.putInt("highscore", s);  // keep the max
    server.send(204);
  });
  server.begin();
}
void loop() { server.handleClient(); }