// Finds sketches and compiles them into native programs, the way the Arduino
// tools would: tabs joined together and missing function prototypes filled in.
import { execFile } from 'node:child_process';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const here = path.dirname(fileURLToPath(import.meta.url));
export const root = path.dirname(here);
const shim = path.join(here, 'shim');
const cache = path.join(os.tmpdir(), `xmas-lights-sim-${os.userInfo().username}`);

export function listShows() {
  return fs.readdirSync(root, { withFileTypes: true })
    .filter(d => d.isDirectory() && fs.existsSync(path.join(root, d.name, `${d.name}.ino`)))
    .map(d => d.name).sort();
}

// Blanks out comments (and optionally strings) without moving anything.
function blank(src, strings) {
  return src.replace(/\/\*[\s\S]*?\*\/|\/\/[^\n]*|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'/g,
    m => (m[0] === '/' || strings) ? m.replace(/[^\n]/g, ' ') : m);
}

export function inspect(source) {
  const code = blank(source, true);
  const list = code.match(/\bpatterns\s*\[[^\]]*\]\s*=\s*\{([^}]*)\}/);
  const hasCurrent = /^\s*(?:static\s+)?(?:u?int\d*(?:_t)?|unsigned int|byte)\s+current\b/m.test(code);
  const patterns = list && hasCurrent ? list[1].split(',').map(s => s.trim()).filter(Boolean) : [];
  const define = name => Number(code.match(new RegExp(`^\\s*#define\\s+${name}\\s+(\\d+)`, 'm'))?.[1]) || null;
  return { patterns, modeSeconds: define('MODE_SECONDS'), pin: define('DATA_PIN') };
}

// Arduino lets you call a function above where it's defined; C++ doesn't.
export function addPrototypes(source, file) {
  const code = blank(source, true);
  const found = [...code.matchAll(/^([A-Za-z_][\w:<>*& \t]*?[\s*&])([A-Za-z_]\w*)\s*\(([^;{}()]*)\)\s*\{/gm)]
    .filter(m => !/^(else|return|struct|class|enum|namespace|typedef|template)\b/.test(m[1]) && !m[3].includes('='));
  const early = found.filter(m => {
    const use = code.search(new RegExp(`\\b${m[2]}\\b`));
    return use < m.index;
  });
  if (!early.length) return source;
  const at = found[0].index;
  const line = source.slice(0, at).split('\n').length;
  return source.slice(0, at) + early.map(m => `${m[1].trim()} ${m[2]}(${m[3]});`.replace(/\s*\n\s*/g, ' ')).join('\n')
    + `\n#line ${line} ${JSON.stringify(file)}\n` + source.slice(at);
}

// On the board, a variable in the .noinit section keeps its value through a press of
// the reset button. Here each one is registered so the runner can carry it across.
export function keepNoInit(source) {
  return source.replace(
    /^([ \t]*[A-Za-z_][\w:<> \t]*?[\s*])([A-Za-z_]\w*)(\s*\[[^\]\n]*\])?\s*__attribute__\s*\(\(\s*section\s*\(\s*"\.noinit"\s*\)\s*\)\)\s*;/gm,
    (_, type, name, dims = '') => `${type}${name}${dims}; static sim::NoInit simNoInit_${name}(&${name}, sizeof ${name});`);
}

const run = (cmd, args) => new Promise(resolve =>
  execFile(cmd, args, { maxBuffer: 1 << 24 }, (error, stdout, stderr) => resolve({ error, stderr })));

export async function build(show) {
  const dir = path.join(root, show);
  const files = fs.readdirSync(dir).filter(f => /\.(ino|h|hpp|cpp)$/.test(f)).sort();
  const tabs = files.filter(f => f.endsWith('.ino'))
    .sort((a, b) => (b === `${show}.ino`) - (a === `${show}.ino`) || a.localeCompare(b));
  const read = f => fs.readFileSync(path.join(dir, f), 'utf8');
  const source = tabs.map(f => `#line 1 ${JSON.stringify(`${show}/${f}`)}\n${read(f)}`).join('\n');
  const info = inspect(source);
  if (!tabs.length || !source.trim()) return { error: `${show}.ino is missing or empty.`, info };

  const main = `#include "Arduino.h"\n${keepNoInit(addPrototypes(source, `${show}/${tabs[0]}`))}\n`
    + (info.patterns.length ? `#define SIM_PATTERNS ${info.patterns.length}\n` : '')
    + `#line 1 "simulator"\n#include "runner.h"\n`;

  const hash = createHash('sha256').update(dir + main);
  for (const f of files.filter(f => !f.endsWith('.ino'))) hash.update(f + read(f));
  for (const f of fs.readdirSync(shim)) hash.update(fs.readFileSync(path.join(shim, f)));
  fs.mkdirSync(cache, { recursive: true, mode: 0o700 });
  const base = path.join(cache, `${show}-${hash.digest('hex').slice(0, 16)}`);
  if (fs.existsSync(base)) return { binary: base, info };

  // Each build gets its own name, then moves into place, so two can't collide.
  const tmp = `${base}.${process.pid}.${Math.random().toString(36).slice(2)}`;
  fs.writeFileSync(`${tmp}.cpp`, main);
  const result = await run(process.env.CXX || 'c++', [
    '-std=c++17', '-O1', '-pthread', '-w', '-fwrapv',
    '-I', shim, '-I', dir, `${tmp}.cpp`,
    ...files.filter(f => f.endsWith('.cpp')).map(f => path.join(dir, f)), '-o', tmp,
  ]);
  fs.rmSync(`${tmp}.cpp`, { force: true });
  if (result.error) {
    const missing = result.error.code === 'ENOENT';
    return { error: missing ? 'No C++ compiler found. On a Mac, run: xcode-select --install' : result.stderr || String(result.error), info };
  }
  fs.renameSync(tmp, base);
  return { binary: base, info };
}
