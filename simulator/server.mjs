#!/usr/bin/env node
// Serves the simulator page. Each open page gets its own running copy of a
// sketch, which is rebuilt and restarted whenever the sketch is saved.
import { execFile, spawn } from 'node:child_process';
import { randomUUID } from 'node:crypto';
import fs from 'node:fs';
import http from 'node:http';
import path from 'node:path';
import readline from 'node:readline';
import { build, listShows, root } from './sketch.mjs';

const port = Number(process.env.PORT) || 4180;
const publicDir = path.join(root, 'simulator', 'public');
const clients = new Map();

class Client {
  constructor(res, show) {
    this.id = randomUUID();
    this.res = res;
    this.show = show;
    this.settings = { pause: 0, speed: 1, pattern: -1 };
    this.generation = 0;
    this.eeprom = '';   // the board's EEPROM, kept while the page is open
    this.noinit = null; // memory that survives the reset button, for the next start
  }
  send(type, data) { this.res.write(`event: ${type}\ndata: ${JSON.stringify(data)}\n\n`); }
  stop() {
    const child = this.child;
    this.child = null;
    child?.kill('SIGKILL');
  }
  async start() {
    const generation = ++this.generation;
    this.send('building', {});
    const began = Date.now();
    let result;
    try { result = await build(this.show); } catch (e) { result = { error: String(e.message) }; }
    if (generation !== this.generation || this.closed) return;
    // A broken save leaves the last working version playing.
    if (result.error) return this.send('failed', { error: result.error });
    this.stop();
    if (this.settings.pattern >= result.info.patterns.length) this.settings.pattern = -1;
    this.send('started', { ...result.info, ms: Date.now() - began, settings: this.settings });
    const env = { ...process.env, SIM_EEPROM: this.eeprom };
    if (this.noinit !== null) env.SIM_NOINIT = this.noinit;
    this.noinit = null;
    const child = this.child = spawn(result.binary, { env, stdio: ['pipe', 'pipe', 'pipe'] });
    child.stdin.on('error', () => {});
    child.on('error', e => this.send('failed', { error: e.message }));
    child.on('exit', (code, signal) => {
      if (this.child !== child) return;
      this.child = null;
      this.send('failed', { error: `The sketch crashed (${signal || `exit code ${code}`}). Check for writes past the end of leds[].` });
    });
    readline.createInterface({ input: child.stdout }).on('line', line => {
      if (this.child !== child) return;
      const [kind, ...rest] = line.split(' ');
      if (kind === 'F') {
        // Drop frames rather than queue them if the page can't keep up.
        if (this.res.writableLength < 1 << 18) this.send('frame', rest.join(' '));
      } else if (kind === 'P') this.send('pattern', Number(rest[0]));
      else if (kind === 'S') this.send('serial', Buffer.from(rest[0] || '', 'hex').toString());
      else if (kind === 'E') this.eeprom = rest[0] || '';
      else if (kind === 'R') { this.noinit = rest[0] || ''; this.stop(); this.start(); }
    });
    for (const [k, v] of Object.entries(this.settings)) this.command(k, v);
    if (this.settings.pause) this.command('step', 40000);
  }
  command(name, value) {
    if (name in this.settings) this.settings[name] = value;
    if (this.child?.stdin.writable) this.child.stdin.write(`${name} ${value}\n`);
  }
}

const reply = (res, code, body, type = 'text/plain') => {
  res.writeHead(code, { 'content-type': `${type}; charset=utf-8`, 'cache-control': 'no-store' });
  res.end(body);
};

const server = http.createServer((req, res) => {
  // Only answer to this computer, whatever name a web page resolves to us.
  if (!/^(localhost|127\.0\.0\.1)(:\d+)?$/.test(req.headers.host || '')) return reply(res, 403, 'Forbidden');
  const url = new URL(req.url, 'http://localhost');
  if (req.method === 'GET' && url.pathname === '/') return reply(res, 200, fs.readFileSync(path.join(publicDir, 'index.html')), 'text/html');
  if (req.method === 'GET' && url.pathname === '/scene.js') return reply(res, 200, fs.readFileSync(path.join(publicDir, 'scene.js')), 'text/javascript');
  if (req.method === 'GET' && url.pathname === '/shows') return reply(res, 200, JSON.stringify(listShows()), 'application/json');
  if (req.method === 'GET' && url.pathname === '/preview') {
    const show = url.searchParams.get('show');
    if (!listShows().includes(show)) return reply(res, 404, 'No such show');
    return build(show).catch(() => ({})).then(({ binary }) => {
      if (!binary) return reply(res, 500, 'Could not build');
      execFile(binary, { env: { ...process.env, SIM_PREVIEW: '1' }, timeout: 2000, killSignal: 'SIGKILL' }, (_, out) => {
        const hex = (out || '').trim().split('\n').filter(l => l.startsWith('F ')).at(-1)?.split(' ')[3] || '';
        reply(res, 200, JSON.stringify((hex.match(/.{6}/g) || []).map(p => p.match(/../g).map(v => parseInt(v, 16)))), 'application/json');
      });
    });
  }
  if (req.method === 'GET' && url.pathname === '/run') {
    const show = url.searchParams.get('show');
    if (!listShows().includes(show)) return reply(res, 404, 'No such show');
    res.writeHead(200, { 'content-type': 'text/event-stream', 'cache-control': 'no-store' });
    const client = new Client(res, show);
    clients.set(client.id, client);
    req.on('close', () => { client.closed = true; client.stop(); clients.delete(client.id); });
    client.send('hello', { id: client.id });
    return client.start();
  }
  if (req.method === 'POST' && url.pathname === '/command') {
    const client = clients.get(url.searchParams.get('id'));
    const name = url.searchParams.get('name'), value = Number(url.searchParams.get('value'));
    if (!client || !Number.isFinite(value)) return reply(res, 400, 'Bad command');
    if (name === 'restart') client.start();
    else if (['pause', 'speed', 'pattern', 'step', 'reset'].includes(name)) client.command(name, value);
    else return reply(res, 400, 'Bad command');
    return reply(res, 200, 'ok');
  }
  reply(res, 404, 'Not found');
});

// Editors save in bursts, and some save by swapping files, so watch the folder
// and wait for it to settle.
const timers = new Map();
const later = (key, fn) => { clearTimeout(timers.get(key)); timers.set(key, setTimeout(fn, 120)); };
fs.watch(root, { recursive: true }, (_, file) => {
  if (!file) return;
  const parts = file.split(path.sep);
  if (parts.length > 1 && parts[0] === 'simulator') {
    if (parts[1] === 'shim') later('shim', () => clients.forEach(c => c.start()));
    return;
  }
  if (parts[0].startsWith('.')) return;
  if (parts.length === 2 && /\.(ino|h|hpp|cpp)$/.test(file)) later(parts[0], () => clients.forEach(c => c.show === parts[0] && c.start()));
  if (parts.length <= 2) later('shows', () => { const shows = listShows(); clients.forEach(c => c.send('shows', shows)); });
});

server.on('error', e => {
  console.error(e.code === 'EADDRINUSE' ? `Port ${port} is busy. Try: PORT=${port + 1} node simulator/server.mjs` : e.message);
  process.exit(1);
});
const stop = () => { clients.forEach(c => c.stop()); process.exit(0); };
process.on('SIGINT', stop);
process.on('SIGTERM', stop);
server.listen(port, '127.0.0.1', () => console.log(`xmas-lights simulator: http://localhost:${port}`));
