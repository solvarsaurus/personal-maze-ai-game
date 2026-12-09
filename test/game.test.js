// Game-logic checks. Run: node test/game.test.js  (Node 18+, no packages)
// Pulls the <script> body out of the sketch and runs it with a stub DOM, canvas and fetch.
const fs = require('fs');
const path = require('path');
const vm = require('vm');

const ino = fs.readFileSync(path.join(__dirname, '..', 'ASCII_maze', 'ASCII_maze.ino'), 'utf8');
const js = ino.match(/<script>([\s\S]*?)<\/script>/)[1];
const GREEN = '#33ff00';

function load() {
  const log = [];   // canvas calls: {op, fillStyle, lineWidth, r}
  const ctx = { fillStyle: '#000', strokeStyle: '#000', lineWidth: 1, lastR: 0,
    fillRect() {}, beginPath() {}, moveTo() {}, stroke() {},
    strokeRect() { log.push({ op: 'strokeRect', lineWidth: this.lineWidth }); },
    arc(x, y, r) { this.lastR = r; },
    fill() { log.push({ op: 'fill', fillStyle: this.fillStyle, r: this.lastR }); } };
  const els = {};
  const el = id => els[id] || (els[id] = { innerText: '', width: 200, height: 210,
    classList: { add() {}, remove() {} }, getContext: () => ctx });
  const posts = [];
  const sandbox = {
    document: { getElementById: el, addEventListener() {} },
    fetch: (url, opt) => { if (opt && opt.method === 'POST') posts.push(url);
      return Promise.resolve({ json: () => ({ score: 0 }) }); },
    setTimeout() {}, requestAnimationFrame() {}, location: {}, Math,
  };
  const c = vm.createContext(sandbox);
  vm.runInContext(js, c);
  const run = code => vm.runInContext(code, c);
  return { run, log, posts };
}

const DIRS = { 37: [-1, 0], 38: [0, -1], 39: [1, 0], 40: [0, 1] };

// Put the player next to one dot, facing it, and tick once. Chasers are removed so they cannot interfere.
function eatOneDot(g) {
  const [W, H] = g.run('[maze[0].length, maze.length]');
  const maze = g.run('maze');
  for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) {
    if (maze[y][x] !== 2 && maze[y][x] !== 3) continue;
    for (const [k, [dx, dy]] of Object.entries(DIRS)) {
      const nx = (x - dx + W) % W, ny = (y - dy + H) % H;
      if (maze[ny][nx] === 1) continue;
      g.run(`ghosts = []; player.x = ${nx}; player.y = ${ny}; player.curDir = ${k}; update();`);
      return;
    }
  }
  throw new Error('no reachable dot');
}

function clearLevel(g) {   // returns dots eaten until the level number changes
  const start = g.run('level');
  let eaten = 0;
  while (g.run('level') === start) { eatOneDot(g); if (++eaten > 1000) break; }
  return eaten;
}

const tests = {
  'M1: eating every dot twice gives level 3, not more'() {
    const g = load();
    g.run('startGame()');
    const dots = g.run('maze.flat().filter(v => v === 2 || v === 3).length');
    const first = clearLevel(g), second = clearLevel(g);
    if (first !== dots || second !== dots) throw new Error(`dots per level: ${first}, ${second}; expected ${dots} each`);
    if (g.run('level') !== 3) throw new Error(`level ${g.run('level')}, expected 3`);
  },

  'M2: player stepping into a chaser ends the game'() {
    const g = load();
    g.run('startGame(); powerTimer = 0; ghosts = [{x: 9, y: 15}]; player.curDir = 37; update();');
    if (!g.run('gameOver')) throw new Error('player walked through the chaser');
    if (g.posts.length !== 1) throw new Error(`${g.posts.length} score POSTs, expected 1`);
  },

  'M2: powered player stepping into a chaser eats it'() {
    const g = load();
    g.run('startGame(); ghosts = [{x: 9, y: 15}]; powerTimer = 10; player.curDir = 37; update();');
    if (g.run('gameOver')) throw new Error('game over while powered');
    if (g.run('score') !== 200) throw new Error(`score ${g.run('score')}, expected 200`);
  },

  'M4: every power dot is drawn green'() {
    const g = load();
    g.run('startGame()');
    g.log.length = 0;
    g.run('draw()');
    const dots = g.log.filter(e => e.op === 'fill' && e.r === 3);
    if (dots.length !== 4) throw new Error(`${dots.length} power dots drawn, expected 4`);
    const bad = dots.filter(e => e.fillStyle !== GREEN);
    if (bad.length) throw new Error(`${bad.length} power dot(s) drawn in ${bad[0].fillStyle}`);
  },

  'S2: walls keep line width 3 after a powered frame'() {
    const g = load();
    g.run('startGame()');
    g.log.length = 0;
    g.run('powerTimer = 10; draw(); draw();');
    const widths = new Set(g.log.filter(e => e.op === 'strokeRect').map(e => e.lineWidth));
    if (widths.size !== 1 || !widths.has(3)) throw new Error(`wall line widths: ${[...widths]}`);
  },

  'M5: the 3 chasers stay on distinct tiles'() {
    const g = load();
    g.run('startGame()');
    let ticks = 0;
    for (; ticks < 60 && !g.run('gameOver'); ticks++) {
      g.run('update()');
      const tiles = g.run('ghosts.map(o => o.x + "," + o.y)');
      if (new Set(tiles).size !== 3) throw new Error(`tick ${ticks + 1}: chasers at ${tiles.join(' ')}`);
    }
    if (ticks < 5) throw new Error(`only ${ticks} ticks ran`);
  },

  'S4: no third-party game names in the sketch or README'() {
    const readme = fs.readFileSync(path.join(__dirname, '..', 'README.md'), 'utf8');
    // pacman-data is the NVS namespace; it stays so stored best scores survive.
    const text = (ino + readme).replace(/pacman-data/g, '');
    const hit = text.match(/pac-?man|namco|blinky|pinky|inky|clyde|ready player/i);
    if (hit) throw new Error(`found "${hit[0]}"`);
  },
};

let failed = 0;
for (const [name, fn] of Object.entries(tests)) {
  try { fn(); console.log(`PASS ${name}`); }
  catch (e) { failed++; console.log(`FAIL ${name}\n     ${e.message}`); }
}
console.log(`\n${Object.keys(tests).length - failed} passed, ${failed} failed`);
process.exit(failed ? 1 : 0);
