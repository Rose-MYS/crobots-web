// CROBOTS web page (2026).  Only the page: buttons, editor, drawing.
// Every game rule (compiling, robot CPU, motion, damage) runs in the
// original C engine (crobots.js, WebAssembly).  This file never computes
// any of it; it only draws what the engine reports through crDrawRobot,
// crDrawMissile, crExplosion and crCycle (see src/screen_web.c).
'use strict';

const COLORS = ['#4fc3f7', '#ffb74d', '#81c784', '#f06292'];
const FIELD = 1000;		// meters (MAX_X, MAX_Y in crobots.h)
const STEP = 30;		// cycles per cr_step: one display update
const EXPLOSION_DRAW = 40;	// drawing only: radius of the outer blast ring
const MY_ROBOT = '__mine__';

const $ = (id) => document.getElementById(id);
const output = $('output');
const canvas = $('field');
const ctx = canvas.getContext('2d');

let engine = null;		// the WebAssembly module
let names = [];			// names of the robots in this battle
let robots = [];		// last reported state of each robot
let missiles = new Map();	// "r.n" -> {r, x, y}, this frame only
let explosions = new Map();	// "r.n" -> {r, x, y, age}
let cycle = 0;
let running = false;
let paused = false;
let stepAcc = 0;

// ---------------------------------------------------------------------
// display functions called by the engine (screen_web.c)

window.crDrawRobot = (n, x, y, damage, heading, speed, scan) => {
  robots[n] = { x, y, damage, heading, speed, scan };
};
window.crDrawMissile = (r, n, x, y) => {
  missiles.set(r + '.' + n, { r, x, y });
};
window.crExplosion = (r, n, x, y) => {
  const key = r + '.' + n;
  const old = explosions.get(key);
  explosions.set(key, { r, x, y, age: old ? old.age : 0, seen: true });
};
window.crCycle = (c) => { cycle = c; };

// ---------------------------------------------------------------------
// output panel: compiler messages from the engine's stdout

function print(text) {
  const line = document.createElement('div');
  line.textContent = text;
  if (/\*\* Error \*\*|could not compile|Cannot play/.test(text)) line.className = 'err';
  else if (/compiled without errors/.test(text)) line.className = 'ok';
  output.appendChild(line);
  output.scrollTop = output.scrollHeight;
}

// ---------------------------------------------------------------------
// robot slots and editor

function buildSlots() {
  const defaults = [MY_ROBOT, 'counter.r', 'rook.r', ''];
  const box = $('slots');
  for (let i = 0; i < 4; i++) {
    const div = document.createElement('div');
    div.className = 'slot';
    const dot = document.createElement('span');
    dot.className = 'dot';
    dot.style.background = COLORS[i];
    const sel = document.createElement('select');
    sel.id = 'slot' + i;
    const opts = [['', '（空）'], [MY_ROBOT, '我的机器人']]
      .concat(CR_SAMPLE_ROBOTS.map((r) => [r.name, r.name + '（示例）']));
    for (const [value, label] of opts) {
      const o = document.createElement('option');
      o.value = value;
      o.textContent = label;
      sel.appendChild(o);
    }
    sel.value = defaults[i];
    div.append(dot, document.createTextNode('位置 ' + (i + 1) + '：'), sel);
    box.appendChild(div);
  }

  const sample = $('sample');
  for (const r of CR_SAMPLE_ROBOTS) {
    const o = document.createElement('option');
    o.value = r.name;
    o.textContent = r.name;
    sample.appendChild(o);
  }
  sample.value = 'rabbit.r';
  $('editor').value = sourceOf('rabbit.r');
  sample.addEventListener('change', () => {
    if ($('editor').value.trim() && !confirm('用示例覆盖编辑框里的代码？')) {
      return;
    }
    $('editor').value = sourceOf(sample.value);
  });
}

function sourceOf(name) {
  const r = CR_SAMPLE_ROBOTS.find((s) => s.name === name);
  return r ? r.source : '';
}

// the robots chosen in the slots, in order, empty slots skipped
function lineUp() {
  const list = [];
  for (let i = 0; i < 4; i++) {
    const v = $('slot' + i).value;
    if (v === MY_ROBOT) {
      list.push({ name: $('myname').value.trim() || 'my.r', source: $('editor').value, color: COLORS[i] });
    } else if (v) {
      list.push({ name: v, source: sourceOf(v), color: COLORS[i] });
    }
  }
  return list;
}

// ---------------------------------------------------------------------
// battle control

let colors = [];

function start() {
  const list = lineUp();
  if (list.length < 2) {
    alert('至少要选两个机器人。');
    return;
  }
  output.textContent = '';
  running = false;
  cycle = 0;
  stepAcc = 0;
  names = [];
  colors = [];
  robots = [];
  missiles = new Map();
  explosions = new Map();
  const failed = [];
  list.forEach((r, slot) => {
    const pName = engine.stringToNewUTF8(r.name);
    const pSrc = engine.stringToNewUTF8(r.source);
    if (engine._cr_load(slot, pName, pSrc)) failed.push(r.name);
    engine._free(pName);
    engine._free(pSrc);
    names[slot] = r.name;
    colors[slot] = r.color;
  });

  if (failed.length) {	// do not fight without them: show where the error is
    $('pause').disabled = true;
    $('result').textContent = '编译失败：' + failed.join('、') + '。错误位置见左下「编译信息」（红字那行，上面就是出错的代码）。';
    $('result').style.color = '#c62828';
    const err = output.querySelector('.err');
    if (err) output.scrollTop = err.offsetTop - output.offsetTop - 60;
    names = [];
    return;
  }

  $('result').textContent = '';
  engine._cr_start();
  running = true;
  paused = false;
  $('pause').disabled = false;
  $('pause').textContent = '暂停';
  $('start').textContent = '重新开战';
}

function frame() {
  if (running && !paused) {
    stepAcc += Number($('speed').value);
    if (stepAcc >= 1) {
      missiles = new Map();			// only what this frame reports
      for (const e of explosions.values()) e.seen = false;
      while (stepAcc >= 1 && running) {
        stepAcc -= 1;
        if (!engine._cr_step(STEP)) finish();
      }
      for (const [k, e] of explosions) {	// an explosion not reported is over
        if (!e.seen) explosions.delete(k);
        else e.age++;
      }
    }
  }
  draw();
  requestAnimationFrame(frame);
}

function finish() {
  running = false;
  stepAcc = 0;
  missiles = new Map();
  explosions = new Map();
  $('pause').disabled = true;
  const w = engine._cr_winner();
  $('result').textContent = w >= 0 ? `胜者：(${w + 1}) ${names[w]}` : '平局（同归于尽）';
  $('result').style.color = w >= 0 ? colors[w] : '#555';
}

// ---------------------------------------------------------------------
// drawing

function toCanvas(x, y) {	// engine: y up, 0..999 m; canvas: y down
  const s = canvas.width / FIELD;
  return [x * s, (FIELD - y) * s];
}

function draw() {
  const s = canvas.width / FIELD;
  ctx.fillStyle = '#10151c';
  ctx.fillRect(0, 0, canvas.width, canvas.height);

  // 100 m grid
  ctx.strokeStyle = '#1d2733';
  ctx.lineWidth = 1;
  for (let m = 100; m < FIELD; m += 100) {
    ctx.beginPath();
    ctx.moveTo(m * s, 0); ctx.lineTo(m * s, canvas.height);
    ctx.moveTo(0, m * s); ctx.lineTo(canvas.width, m * s);
    ctx.stroke();
  }

  // explosions
  for (const e of explosions.values()) {
    const [cx, cy] = toCanvas(e.x, e.y);
    const fade = Math.max(0.15, 1 - e.age / 6);
    ctx.fillStyle = `rgba(255, 140, 40, ${0.35 * fade})`;
    ctx.beginPath(); ctx.arc(cx, cy, EXPLOSION_DRAW * s, 0, 2 * Math.PI); ctx.fill();
    ctx.fillStyle = `rgba(255, 230, 120, ${0.8 * fade})`;
    ctx.beginPath(); ctx.arc(cx, cy, EXPLOSION_DRAW * s * 0.35, 0, 2 * Math.PI); ctx.fill();
  }

  // robots
  robots.forEach((r, n) => {
    if (!r) return;
    const [cx, cy] = toCanvas(r.x, r.y);
    const dead = r.damage >= 100;
    if (!dead) {	// scanner direction
      const a = r.scan * Math.PI / 180;
      ctx.strokeStyle = colors[n] + '55';
      ctx.lineWidth = 1;
      ctx.beginPath(); ctx.moveTo(cx, cy);
      ctx.lineTo(cx + Math.cos(a) * 60, cy - Math.sin(a) * 60); ctx.stroke();
    }
    ctx.fillStyle = dead ? '#555' : colors[n];
    ctx.beginPath(); ctx.arc(cx, cy, 9, 0, 2 * Math.PI); ctx.fill();
    if (!dead) {	// heading
      const a = r.heading * Math.PI / 180;
      ctx.strokeStyle = '#fff';
      ctx.lineWidth = 2;
      ctx.beginPath(); ctx.moveTo(cx, cy);
      ctx.lineTo(cx + Math.cos(a) * 14, cy - Math.sin(a) * 14); ctx.stroke();
    }
    ctx.fillStyle = dead ? '#999' : '#000';
    ctx.font = 'bold 11px monospace';
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(dead ? '×' : String(n + 1), cx, cy + 0.5);
  });

  // missiles
  for (const m of missiles.values()) {
    const [cx, cy] = toCanvas(m.x, m.y);
    ctx.fillStyle = '#fff';
    ctx.beginPath(); ctx.arc(cx, cy, 3, 0, 2 * Math.PI); ctx.fill();
    ctx.strokeStyle = colors[m.r];
    ctx.lineWidth = 1.5;
    ctx.stroke();
  }

  $('cycle').textContent = 'CPU 周期：' + cycle;
  drawStats();
}

let lastStats = '';
function drawStats() {
  let html = '';
  names.forEach((name, n) => {
    const r = robots[n] || { damage: 0, speed: 0, heading: 0, scan: 0, x: 0, y: 0 };
    const dead = r.damage >= 100;
    html += `<div class="stat${dead ? ' dead' : ''}" style="border-left-color:${colors[n]}">`
      + `<span class="name">(${n + 1}) ${escapeHtml(name)}</span>${dead ? ' 已被摧毁' : ''}`
      + `<div class="bar"><div style="width:${r.damage}%"></div></div>`
      + `伤害 ${pad(r.damage)}%  速度 ${pad(r.speed)}<br>`
      + `方向 ${pad(r.heading)}°  扫描 ${pad(r.scan)}°<br>`
      + `位置 (${pad(r.x)}, ${pad(r.y)})</div>`;
  });
  if (html !== lastStats) {
    $('stats').innerHTML = html;
    lastStats = html;
  }
}

function pad(v) { return String(v).padStart(3, ' '); }
function escapeHtml(s) {
  return s.replace(/[&<>"]/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
}

// ---------------------------------------------------------------------

buildSlots();
draw();
$('start').disabled = true;
$('start').textContent = '载入引擎…';

createCrobots({ print, printErr: print }).then((m) => {
  engine = m;
  $('start').disabled = false;
  $('start').textContent = '开战';
  $('start').addEventListener('click', start);
  $('pause').addEventListener('click', () => {
    paused = !paused;
    $('pause').textContent = paused ? '继续' : '暂停';
  });
  requestAnimationFrame(frame);
  if (location.hash === '#autostart') start();	// for automatic screenshots
});
