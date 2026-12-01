// Draws the room. The tree, basket and presents are painted once as plain
// "what colour is it" pictures. Every frame WebGL splats the LEDs into a small
// light map, and multiplying the two lights the needles with the real colours.
const TW = 1200, TH = 1400, LS = 5;      // texture size, and how much smaller the light map is
const CX = 600, TOP = 120, FOOT = 1075, FLOOR = 1290, PITCH = 0.2;

let seed = 7;
const rnd = (a = 1, b) => {
  seed = (seed * 1664525 + 1013904223) >>> 0;
  const r = seed / 4294967296;
  return b === undefined ? r * a : a + r * (b - a);
};
const make = (w, h) => Object.assign(document.createElement('canvas'), { width: w, height: h });
const reach = t => 18 + 430 * Math.pow(t, 0.86);    // branch length at height t (0 tip, 1 foot)

function needles(c, x0, y0, x1, y1, sag, len, tone) {
  // A twig along a drooping curve, with needles swept towards its tip.
  const n = Math.max(4, Math.hypot(x1 - x0, y1 - y0) / 2.6) | 0;
  const mx = (x0 + x1) / 2, my = (y0 + y1) / 2 - sag;
  c.lineWidth = 1.7;
  c.strokeStyle = `rgb(${58 * tone},${46 * tone},${32 * tone})`;
  c.beginPath(); c.moveTo(x0, y0); c.quadraticCurveTo(mx, my, x1, y1); c.stroke();
  for (let i = 0; i < n; i++) {
    const u = i / n, v = 1 - u;
    const x = v * v * x0 + 2 * u * v * mx + u * u * x1, y = v * v * y0 + 2 * u * v * my + u * u * y1;
    const a = Math.atan2(2 * v * (my - y0) + 2 * u * (y1 - my), 2 * v * (mx - x0) + 2 * u * (x1 - mx));
    const bright = tone * (0.55 + 0.45 * u) * rnd(0.72, 1.15), l = len * (1 - 0.45 * u) * rnd(0.75, 1.15);
    c.lineWidth = rnd(0.9, 1.7);
    c.strokeStyle = `rgb(${74 * bright | 0},${124 * bright | 0},${82 * bright | 0})`;
    c.beginPath();
    for (const side of [-1, 1]) {
      const b = a + side * rnd(0.55, 1.05);
      c.moveTo(x, y); c.lineTo(x + Math.cos(b) * l, y + Math.sin(b) * l);
    }
    c.stroke();
  }
}

function branch(c, t, phi) {
  const L = reach(t) * rnd(0.84, 1.08), front = Math.cos(phi);
  const y0 = TOP + (FOOT - TOP) * t - 34 * (1 - t), droop = 18 + L * 0.17;
  const at = u => [CX + Math.sin(phi) * L * u, y0 + droop * u * u + front * L * u * PITCH - (u > .8 ? (u - .8) * L * .12 : 0)];
  const tone = 0.42 + 0.3 * (front + 1) / 2 + rnd(0.12);
  const twigs = 2 + L / 26 | 0;
  for (let i = 0; i < twigs; i++) {
    const u = 0.22 + 0.74 * i / twigs, [x, y] = at(u), [tx, ty] = at(Math.min(1.05, u + 0.22));
    const l = (16 + L * 0.2) * (1.1 - u * 0.55);
    for (const side of [-1, 1]) {
      const a = Math.atan2(ty - y, tx - x) + side * rnd(0.45, 0.8);
      needles(c, x, y, x + Math.cos(a) * l, y + Math.sin(a) * l * 0.8 + 5, 3, 9 + t * 3, tone * (0.6 + 0.5 * u));
    }
  }
  const [bx, by] = at(0.15), [ex, ey] = at(1);
  needles(c, bx, by, ex, ey, 6, 10 + t * 4, tone * 1.12);
}

// The wire swings across the front of the cone, plug end at the foot.
const ROWS = 8, wirePath = [];
for (let i = 0; i < ROWS; i++) for (let k = i ? 1 : 0; k <= 48; k++) {
  const u = k / 48, t = 0.97 - (i + u) / ROWS * 0.9;
  const phi = (i % 2 ? 1 - 2 * u : 2 * u - 1) * 1.32, R = reach(t) * 0.86;
  wirePath.push([CX + Math.sin(phi) * R, TOP + (FOOT - TOP) * t - 34 * (1 - t) + R * 0.1 + Math.cos(phi) * R * PITCH + Math.sin(k * 1.3 + i) * 3]);
}
const along = [0];
for (let i = 1; i < wirePath.length; i++) along.push(along[i - 1] + Math.hypot(wirePath[i][0] - wirePath[i - 1][0], wirePath[i][1] - wirePath[i - 1][1]));

function strokeWire(c, colour, width, dy) {
  c.strokeStyle = colour; c.lineWidth = width; c.lineJoin = 'round';
  c.beginPath();
  c.moveTo(wirePath[0][0] - 10, FLOOR - 6);
  c.quadraticCurveTo(wirePath[0][0] - 34, FLOOR - 70, wirePath[0][0], wirePath[0][1] + dy);
  wirePath.forEach(([x, y]) => c.lineTo(x, y + dy));
  c.stroke();
}

function present(c, x, y, w, h, body, ribbon) {
  const d = w * 0.16;
  const face = (fill, pts) => { c.fillStyle = fill; c.beginPath(); pts.forEach(p => c.lineTo(...p)); c.fill(); };
  const shade = (k, [r, g, b]) => `rgb(${r * k},${g * k},${b * k})`;
  face(shade(0.55, body), [[x + w, y], [x + w + d, y - d], [x + w + d, y - d - h], [x + w, y - h]]);
  face(shade(1.15, body), [[x, y - h], [x + d, y - h - d], [x + w + d, y - h - d], [x + w, y - h]]);
  const g = c.createLinearGradient(0, y - h, 0, y);
  g.addColorStop(0, shade(1, body)); g.addColorStop(1, shade(0.62, body));
  face(g, [[x, y], [x + w, y], [x + w, y - h], [x, y - h]]);
  const m = x + w * 0.46, rw = w * 0.1;
  face(shade(0.95, ribbon), [[m, y], [m + rw, y], [m + rw, y - h], [m, y - h]]);
  face(shade(1.1, ribbon), [[m, y - h], [m + d, y - h - d], [m + rw + d, y - h - d], [m + rw, y - h]]);
  const bx = m + rw / 2 + d / 2, by = y - h - d / 2;
  for (const s of [-1, 1]) {
    c.fillStyle = shade(s < 0 ? 1 : 0.8, ribbon);
    c.beginPath(); c.moveTo(bx, by);
    c.bezierCurveTo(bx + s * w * 0.12, by - w * 0.3, bx + s * w * 0.4, by - w * 0.2, bx, by); c.fill();
  }
  c.fillStyle = shade(0.7, ribbon);
  c.beginPath(); c.ellipse(bx, by - 2, w * 0.045, w * 0.04, 0, 0, 7); c.fill();
}

function paintTree() {
  const tree = make(TW, TH), c = tree.getContext('2d');
  c.lineCap = 'round';
  // Wicker basket and trunk.
  c.fillStyle = '#4a3626'; c.fillRect(CX - 19, 1060, 38, 140);
  for (let row = 0; row < 11; row++) for (let i = 0; i < 18; i++) {
    const half = 112 - row * 2.6, a = (i / 17) * 2 - 1, x = CX + Math.sin(a * 1.5) * half, shade = (0.45 + 0.55 * Math.cos(a * 1.25)) * ((row + i) % 2 ? 1 : 0.78);
    c.fillStyle = `rgb(${158 * shade},${116 * shade},${74 * shade})`;
    c.beginPath(); c.ellipse(x, 1192 + row * 8.8 + Math.cos(a * 1.5) * 9, 10 * Math.cos(a * 1.3) + 3, 5.2, 0, 0, 7); c.fill();
  }
  c.strokeStyle = '#8a6542'; c.lineWidth = 10;
  c.beginPath(); c.ellipse(CX, 1188, 115, 13, 0, 0, Math.PI); c.stroke();
  // Deep shade inside the tree, so gaps between branches read as depth.
  c.fillStyle = '#0c1a12';
  c.beginPath(); c.moveTo(CX, TOP + 10);
  for (let t = 0; t <= 1.001; t += 0.05) c.lineTo(CX + reach(t) * 0.66, TOP + (FOOT - TOP) * t + reach(t) * 0.1);
  for (let t = 1; t >= -0.001; t -= 0.05) c.lineTo(CX - reach(t) * 0.66, TOP + (FOOT - TOP) * t + reach(t) * 0.1);
  c.fill();
  // Branches: back to front, and lower tiers first so upper ones overlap them.
  for (let pass = 0; pass < 3; pass++) for (let i = 30; i >= 0; i--) {
    const t = i / 30, count = 4 + t * 7 | 0;
    for (let k = 0; k < count; k++) {
      const s = ((k + rnd(0.15, 0.85)) / count) * 2 - 1;
      const phi = pass === 0 ? Math.PI - s * 1.5 : s * (pass === 1 ? 1.7 : 1.3);
      branch(c, Math.min(1, Math.max(0.01, t + rnd(-0.014, 0.014))), phi);
    }
  }
  needles(c, CX, TOP + 50, CX, TOP - 22, 0, 13, 0.8);
  // Wire, then sprigs in front so it threads in and out of the branches.
  strokeWire(c, 'rgba(0,0,0,.45)', 5, 4);
  strokeWire(c, '#24422f', 3, 0);
  for (let i = 8; i < wirePath.length; i += 1) {
    if (rnd() < 0.45) continue;
    const [x, y] = wirePath[i], out = (x - CX) / 430;
    const a = Math.PI / 2 - out * 1.1 + rnd(-0.5, 0.5), l = rnd(20, 42);
    needles(c, x - Math.cos(a) * l * 0.6, y - Math.sin(a) * l * 0.6, x + Math.cos(a) * l * 0.5, y + Math.sin(a) * l * 0.4, 2, 10, rnd(0.62, 0.85));
  }
  // A folded-metal star.
  for (let i = 0; i < 10; i++) {
    const p = k => { const a = -Math.PI / 2 + k * Math.PI / 5, r = k % 2 ? 19 : 46; return [CX + Math.cos(a) * r, 78 + Math.sin(a) * r]; };
    c.fillStyle = i % 2 ? '#a9812f' : '#f0cd74';
    c.beginPath(); c.moveTo(CX, 78); c.lineTo(...p(i)); c.lineTo(...p(i + 1)); c.fill();
  }
  present(c, 345, 1300, 140, 92, [150, 44, 48], [226, 196, 128]);
  present(c, 275, 1330, 92, 58, [222, 212, 190], [160, 48, 50]);
  present(c, 730, 1308, 168, 66, [46, 88, 78], [222, 210, 184]);
  present(c, 764, 1237, 96, 50, [206, 168, 96], [128, 40, 46]);
  return tree;
}

function paintRoom(c, w, h, floor) {
  const wall = c.createLinearGradient(0, 0, 0, floor);
  wall.addColorStop(0, '#12151d'); wall.addColorStop(1, '#1d2029');
  c.fillStyle = wall; c.fillRect(0, 0, w, floor);
  // Panelled wall.
  const panel = Math.max(120, h * 0.3), n = Math.ceil(w / panel / 2) + 1, inset = panel * 0.1;
  for (let i = -n; i < n; i++) {
    const x = w / 2 + i * panel + inset;
    for (const [y, ph] of [[h * 0.04, floor * 0.64], [h * 0.04 + floor * 0.64 + inset * 1.4, floor * 0.36 - h * 0.1 - inset * 1.4]]) {
      c.strokeStyle = 'rgba(0,0,0,.28)'; c.lineWidth = 2; c.strokeRect(x, y, panel - inset * 2, ph);
      c.strokeStyle = 'rgba(190,205,235,.045)'; c.lineWidth = 1; c.strokeRect(x + 2, y + 2, panel - inset * 2 - 4, ph - 4);
    }
  }
  const board = h * 0.035;
  c.fillStyle = '#232631'; c.fillRect(0, floor - board, w, board);
  c.fillStyle = 'rgba(200,215,240,.07)'; c.fillRect(0, floor - board, w, 1);
  // Oak boards running towards the viewer.
  const wood = c.createLinearGradient(0, floor, 0, h);
  wood.addColorStop(0, '#1b130f'); wood.addColorStop(1, '#2c1e15');
  c.fillStyle = wood; c.fillRect(0, floor, w, h - floor);
  c.lineWidth = 1;
  for (let i = -30; i <= 30; i++) {
    const x0 = w / 2 + i * h * 0.075, x1 = w / 2 + i * h * 0.14;
    c.strokeStyle = 'rgba(0,0,0,.35)';
    c.beginPath(); c.moveTo(x0, floor); c.lineTo(x1, h); c.stroke();
  }
}


// Everything positional is in texture units (TW x TH), which map 1:1 onto both
// the light map and the tree on screen.
const POINTS = `#version 300 es
layout(location=0) in vec2 spot;
layout(location=1) in vec3 rgb;
uniform vec2 origin, view;     // where the tree sits, and the size of the target
uniform float scale, size;
out vec3 col;
void main() {
  col = rgb;
  gl_Position = vec4((origin + spot * scale) / view * 2. - 1., 0, 1);
  #ifdef SCREEN
  gl_Position.y = -gl_Position.y;
  #endif
  gl_PointSize = size;
}`;
const HEAD = '#version 300 es\nprecision highp float;\nin vec3 col; out vec4 o;\n';
const LIGHT = HEAD + `uniform float spread;
void main() {
  float d = length(gl_PointCoord * 2. - 1.);
  if (d > 1.) discard;
  float a = d < .16 ? mix(.95, .5, d / .16) : d < .45 ? mix(.5, .15, (d - .16) / .29) : mix(.15, 0., (d - .45) / .55);
  o = vec4(col * a * spread, 1);
}`;
// A frosted dome on a dark socket. Colours are premultiplied.
const BULB = HEAD + `uniform float radius;   // in pixels
void main() {
  vec2 p = (gl_PointCoord * 2. - 1.) * 1.7;
  float aa = 1.7 / max(radius, 1.);
  float socket = 1. - smoothstep(.8 - aa, .8, length((p - vec2(0, .75)) * vec2(1.1, 1)));
  float d = length(p), dome = 1. - smoothstep(1. - aa, 1., d);
  vec4 c = vec4(vec3(.059, .102, .078), 1) * socket;
  vec3 body = vec3(.24, .275, .26) + .16 * (1. - smoothstep(.2, .34, length(p + vec2(.3, .35))));
  float peak = max(col.r, max(col.g, col.b));
  vec3 hot = col + (peak - col) * .72;
  vec3 lit = d < .45 ? mix(hot, (hot + col) * .5, d / .45) : mix((hot + col) * .5, col, min(1., (d - .45) / .55));
  body = mix(body, lit, peak > 0. ? .38 + .6 * peak : 0.);
  o = c * (1. - dome) + vec4(body, 1) * dome;
}`;
const BLOOM = HEAD + `void main() {
  float d = length(gl_PointCoord * 2. - 1.);
  if (d > 1.) discard;
  float a = d < .14 ? mix(.62, .36, d / .14) : d < .34 ? mix(.36, .1, (d - .14) / .2) : mix(.1, 0., (d - .34) / .66);
  o = vec4(col * a, 1);
}`;
const QUAD = `#version 300 es
out vec2 uv;
void main() { uv = vec2(gl_VertexID & 1, gl_VertexID >> 1) * 2.; gl_Position = vec4(uv * 2. - 1., 0, 1); uv.y = 1. - uv.y; }`;
const ROOM = `#version 300 es
precision highp float;
in vec2 uv; out vec4 o;
uniform sampler2D room, ambient, albedo, light;
uniform vec2 origin, view;
uniform float scale, floorY;
uniform vec3 mean;
const vec2 T = vec2(${TW}, ${TH});
void main() {
  vec2 px = uv * view, p = (px - origin) / scale;   // page position, then tree position
  vec3 c = texture(room, uv).rgb;
  float d = distance(p, vec2(${CX}, 640)) / 1000.;
  float wall = d < .4 ? mix(.44, .2, d / .4) : max(0., mix(.2, 0., (d - .4) / .6));
  c += mean * wall;
  if (px.y > floorY) {
    // Polished boards mirror the lower lights, squashed by the viewing angle.
    float f = (floorY - origin.y) / scale;
    vec2 m = vec2((p.x - ${CX}.) / 1.05 + ${CX}., ${FLOOR}. - (p.y - f - 70.) / .22) / T;
    if (all(greaterThan(m, vec2(0))) && all(lessThan(m, vec2(1)))) {
      vec3 r = vec3(0);
      for (int i = -2; i <= 2; i++) r += texture(light, m + vec2(0, float(i) * .03)).rgb;
      c += r * .075 * smoothstep(0., 60., p.y - f);
    }
  }
  vec2 t = p / T;
  if (all(greaterThan(t, vec2(0))) && all(lessThan(t, vec2(1)))) {
    vec4 a = texture(ambient, t);
    c = c * (1. - a.a) + a.rgb + texture(light, t).rgb * texture(albedo, t).rgb;
  }
  o = vec4(c, 1);
}`;

export class Scene {
  constructor(canvas) {
    this.canvas = canvas;
    this.tree = paintTree();
    const layer = (op, fill, back) => {
      const m = make(TW, TH), g = m.getContext('2d');
      g.drawImage(this.tree, 0, 0);
      g.globalCompositeOperation = op; g.fillStyle = fill; g.fillRect(0, 0, TW, TH);
      if (back) { g.globalCompositeOperation = 'destination-in'; g.drawImage(this.tree, 0, 0); }
      return m;
    };
    this.ambient = layer('source-atop', 'rgba(9,13,24,.64)');
    // Needles are waxy, so they bounce back more red and blue than their flat colour suggests.
    this.albedo = layer('color-dodge', 'rgb(135,70,125)', true);
    this.room = make(1, 1);
    this.n = 0;
    this.places = [];
    this.spots = [];
    this.rgb = [];
    canvas.addEventListener('webglcontextlost', e => { e.preventDefault(); this.gl = null; });
    canvas.addEventListener('webglcontextrestored', () => { this.init(); if (this.w) { this.layout(this.w, this.h, this.n); this.draw(this.rgb); } });
    this.init();
  }
  init() {
    const gl = this.gl = this.canvas.getContext('webgl2', { alpha: false, antialias: false });
    if (!gl) return;
    const compile = (type, src) => {
      const sh = gl.createShader(type);
      gl.shaderSource(sh, src); gl.compileShader(sh);
      if (!gl.getShaderParameter(sh, gl.COMPILE_STATUS)) throw new Error(gl.getShaderInfoLog(sh));
      return sh;
    };
    const program = (v, f) => {
      const p = gl.createProgram(), u = {};
      gl.attachShader(p, compile(gl.VERTEX_SHADER, v)); gl.attachShader(p, compile(gl.FRAGMENT_SHADER, f)); gl.linkProgram(p);
      for (let i = gl.getProgramParameter(p, gl.ACTIVE_UNIFORMS); i--;) { const { name } = gl.getActiveUniform(p, i); u[name] = gl.getUniformLocation(p, name); }
      return { p, u };
    };
    const onScreen = POINTS.replace('300 es', '300 es\n#define SCREEN');
    this.lightProg = program(POINTS, LIGHT);
    this.bulbProg = program(onScreen, BULB);
    this.bloomProg = program(onScreen, BLOOM);
    this.roomProg = program(QUAD, ROOM);

    gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, true);
    const texture = (src, mip) => {
      const t = gl.createTexture();
      gl.bindTexture(gl.TEXTURE_2D, t);
      for (const k of [gl.TEXTURE_WRAP_S, gl.TEXTURE_WRAP_T]) gl.texParameteri(gl.TEXTURE_2D, k, gl.CLAMP_TO_EDGE);
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, mip ? gl.LINEAR_MIPMAP_LINEAR : gl.LINEAR);
      if (src) gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, src);
      else gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, TW / LS, TH / LS, 0, gl.RGBA, gl.UNSIGNED_BYTE, null);
      if (mip) gl.generateMipmap(gl.TEXTURE_2D);
      return t;
    };
    this.tex = { room: texture(this.room), ambient: texture(this.ambient, true), albedo: texture(this.albedo, true), light: texture(null) };
    this.fbo = gl.createFramebuffer();
    gl.bindFramebuffer(gl.FRAMEBUFFER, this.fbo);
    gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, this.tex.light, 0);
    this.vao = gl.createVertexArray(); this.none = gl.createVertexArray();
    gl.bindVertexArray(this.vao);
    this.spotBuf = gl.createBuffer(); this.rgbBuf = gl.createBuffer();
    gl.bindBuffer(gl.ARRAY_BUFFER, this.spotBuf); gl.enableVertexAttribArray(0); gl.vertexAttribPointer(0, 2, gl.FLOAT, false, 0, 0);
    gl.bindBuffer(gl.ARRAY_BUFFER, this.rgbBuf); gl.enableVertexAttribArray(1); gl.vertexAttribPointer(1, 3, gl.UNSIGNED_BYTE, true, 0, 0);
  }
  layout(w, h, n) {
    const d = this.d = Math.min(devicePixelRatio || 1, 2);
    this.w = w; this.h = h; this.n = n;
    const s = this.s = Math.min(h / (TH - 10), w / 1010);
    this.x = w / 2 - CX * s;
    this.y = Math.max(0, (h - TH * s) / 2);
    this.floor = this.y + 1215 * s;
    const pw = Math.max(1, Math.round(w * d)), ph = Math.max(1, Math.round(h * d));
    if (this.canvas.width !== pw || this.canvas.height !== ph || this.room.width !== pw) {
      this.canvas.width = this.room.width = pw;
      this.canvas.height = this.room.height = ph;
      const r = this.room.getContext('2d');
      r.setTransform(d, 0, 0, d, 0, 0);
      paintRoom(r, w, h, this.floor);
      const sh = r.createRadialGradient(0, 0, 0, 0, 0, 1);
      sh.addColorStop(0, 'rgba(0,0,0,.75)'); sh.addColorStop(1, 'rgba(0,0,0,0)');
      r.save(); r.translate(w / 2, this.y + FLOOR * s); r.scale(440 * s, 70 * s);
      r.fillStyle = sh; r.fillRect(-1, -1, 2, 2); r.restore();
    }
    this.spots = [];
    for (let i = 0, j = 1; i < n; i++) {
      const want = n > 1 ? along.at(-1) * i / (n - 1) : 0;
      while (j < along.length - 1 && along[j] < want) j++;
      const u = Math.max(0, Math.min(1, (want - along[j - 1]) / (along[j] - along[j - 1])));
      const [p, q] = [wirePath[j - 1], wirePath[j]];
      this.spots.push([p[0] + (q[0] - p[0]) * u, p[1] + (q[1] - p[1]) * u]);
    }
    this.places = this.spots.map(([x, y]) => [this.x + x * s, this.y + y * s]);
    const gl = this.gl;
    if (!gl) return;
    gl.bindTexture(gl.TEXTURE_2D, this.tex.room);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, this.room);
    gl.bindBuffer(gl.ARRAY_BUFFER, this.spotBuf);
    gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(this.spots.flat()), gl.STATIC_DRAW);
  }
  draw(rgb) {
    this.rgb = rgb;
    const { gl, d, n } = this;
    if (!gl) return;
    const use = ({ p, u }, values) => { gl.useProgram(p); for (const k in values) if (u[k]) [, gl.uniform1f, gl.uniform2f, gl.uniform3f][values[k].length].call(gl, u[k], ...values[k]); };
    gl.bindVertexArray(this.vao);
    gl.bindBuffer(gl.ARRAY_BUFFER, this.rgbBuf);
    gl.bufferData(gl.ARRAY_BUFFER, new Uint8Array(rgb.flat()), gl.DYNAMIC_DRAW);

    gl.bindFramebuffer(gl.FRAMEBUFFER, this.fbo);
    gl.viewport(0, 0, TW / LS, TH / LS);
    gl.clearColor(0, 0, 0, 1); gl.clear(gl.COLOR_BUFFER_BIT);
    gl.enable(gl.BLEND); gl.blendFunc(gl.ONE, gl.ONE);
    // Long strips overlap more, so each light adds less.
    use(this.lightProg, { origin: [0, 0], view: [TW, TH], scale: [1], size: [330 / LS], spread: [Math.min(1, 7.1 / Math.sqrt(n || 1))] });
    gl.drawArrays(gl.POINTS, 0, n);

    gl.bindFramebuffer(gl.FRAMEBUFFER, null);
    gl.viewport(0, 0, this.canvas.width, this.canvas.height);
    gl.disable(gl.BLEND);
    gl.bindVertexArray(this.none);
    const mean = [0, 1, 2].map(k => rgb.reduce((a, c) => a + c[k], 0) / (n || 1) / 255);
    const place = { origin: [this.x, this.y], view: [this.w, this.h], scale: [this.s] };
    use(this.roomProg, { ...place, floorY: [this.floor], mean });
    ['room', 'ambient', 'albedo', 'light'].forEach((k, i) => { gl.activeTexture(gl.TEXTURE0 + i); gl.bindTexture(gl.TEXTURE_2D, this.tex[k]); gl.uniform1i(this.roomProg.u[k], i); });
    gl.activeTexture(gl.TEXTURE0);
    gl.drawArrays(gl.TRIANGLES, 0, 3);

    const R = Math.max(1.6, Math.min(8.4, 60 / Math.sqrt(n || 1)) * this.s) * d;
    gl.bindVertexArray(this.vao);
    gl.enable(gl.BLEND); gl.blendFunc(gl.ONE, gl.ONE_MINUS_SRC_ALPHA);
    use(this.bulbProg, { ...place, size: [R * 3.4], radius: [R] });
    gl.drawArrays(gl.POINTS, 0, n);
    gl.blendFunc(gl.ONE, gl.ONE);
    use(this.bloomProg, { ...place, size: [R * 13] });
    gl.drawArrays(gl.POINTS, 0, n);
  }
}
