// Rebuild the game's original finishes using node and @napi-rs/canvas.
// No photos, glyphs, or downloaded artwork are embedded. The glass bands use
// a low-contrast sky / canopy reflection behind real depth and mullions.
const fs = require('node:fs');
const path = require('node:path');
const { createCanvas } = require('@napi-rs/canvas');
const canvas = createCanvas(2048, 2048),
  ctx = canvas.getContext('2d');
let seed = 2190419;
function rand() {
  seed = (Math.imul(1664525, seed) + 1013904223) >>> 0;
  return seed / 4294967296;
}
const pick = (a) => a[Math.floor(rand() * a.length)];
const rgba = (r, g, b, a = 1) => 'rgba(' + [r, g, b, a].join(',') + ')';
const grey = (v, a) => rgba(v, v, v, a);
function rect(x, y, w, h, col) {
  ctx.fillStyle = col;
  ctx.fillRect(x, y, w, h);
}
function panel(x, y, w, h, draw) {
  ctx.save();
  ctx.translate(x, y);
  ctx.beginPath();
  ctx.rect(0, 0, w, h);
  ctx.clip();
  draw(w, h);
  ctx.restore();
}
function gradient(x, y, w, h, palette, side = false) {
  let g = ctx.createLinearGradient(x, y, side ? x + w : x, side ? y : y + h);
  palette.forEach((c, i) => g.addColorStop(i / (palette.length - 1), c));
  rect(x, y, w, h, g);
}
function stroke(x, y, a, b, w, color) {
  ctx.beginPath();
  ctx.moveTo(x, y);
  ctx.lineTo(a, b);
  ctx.lineWidth = w;
  ctx.strokeStyle = color;
  ctx.stroke();
}
function foliage(x, y, w, h, c) {
  ctx.beginPath();
  ctx.ellipse(x, y, w, h, rand() * Math.PI, 0, Math.PI * 2);
  ctx.fillStyle = c;
  ctx.fill();
}
function reflectedTree(x, ground, sz, strength) {
  const shade = (lite) => rgba(13 + lite * 0.41, 31 + lite * 0.7, 38 + lite * 0.28, strength);
  function twig(x, y, length, ang, n) {
    let a = x + Math.sin(ang) * length,
      b = y - Math.cos(ang) * length;
    stroke(x, y, a, b, Math.max(1, length * 0.068), shade(1));
    if (n > 0) {
      for (let k = -1; k < 2; k++)
        twig(a, b, length * (0.54 + 0.26 * rand()), ang + k * 0.47 + rand() * 0.38 - 0.19, n - 1);
    } else {
      for (let j = 0; j < 5; j++) {
        let angle = rand() * 6.28,
          r = rand() * sz * 0.118;
        let p = a + Math.cos(angle) * r,
          q = b + Math.sin(angle) * r;
        for (let i = 0; i < 29; i++) {
          let u = rand() * 6.28,
            t = rand() * sz * 0.058;
          foliage(
            p + Math.cos(u) * t,
            q + Math.sin(u) * t,
            (0.006 + 0.01 * rand()) * sz,
            sz * 0.007,
            shade(rand() * 29)
          );
        }
      }
    }
  }
  twig(x, ground, 0.345 * sz, (rand() - 0.5) * 0.5, 4);
}
function reflection(w, h, style) {
  const dark = style === 'entry',
    blue = style === 'cobalt';
  const colors = dark
    ? ['#39444b', '#4d6365', '#728281', '#414f4c', '#314043', '#3a4443']
    : blue
      ? ['#344875', '#354d84', '#3c5893', '#43639d', '#406098', '#2d466b']
      : ['#7694ae', '#83a1be', '#6986a2', '#63809b', '#536c83', '#334b5d'];
  gradient(0, 0, w, h, colors);
  for (let i = 0; i < 12; i++) {
    let yy = h * 0.22 + rand() * h * 0.66;
    gradient(
      rand() * w - 150,
      yy,
      180 + rand() * 400,
      1 + rand() * 10,
      ['#ffffff00', '#ffffff09', '#ffffff00'],
      true
    );
  }
  ctx.save();
  ctx.translate(blue ? -50 : 520, dark ? 289 : 277);
  ctx.transform(1, blue ? 0.13 : -0.077, 0.012, 1, 0, 0);
  rect(0, 0, 385, 270, grey(182, 0.16));
  rect(0, 0, 385, 5, grey(230, 0.23));
  for (let i = 0; i < 10; i++)
    for (let j = 0; j < 5; j++) {
      rect(i * 38 + 6, 13 + j * 49, 25, 32, rgba(21, 32, 55, 0.34 + rand() * 0.1));
      rect(i * 38 + 6, 13 + j * 49, 25, 3, grey(20, 0.19));
      rect(i * 38 + 6, 20 + j * 49, 25, 1, grey(190, 0.28));
      rect(i * 38 + 18, 20 + j * 49, 1, 25, grey(210, 0.24));
    }
  ctx.restore();
  const sizes = dark
    ? [354, 417, 270, 320, 217, 286, 400]
    : blue
      ? [146, 95, 43, 60, 108, 264, 369]
      : [271, 330, 185, 91, 150, 220, 176];
  sizes.forEach((size, i) => reflectedTree(154 * i + 43, h + 24, size, dark ? 0.35 : 0.17));
  if (dark) {
    for (let i = 0; i < 19; i++) {
      let x = i * 63 + rand() * 26;
      rect(x, 322, 3, 190, rgba(5, 14, 19, 0.43));
      rect(x + 3, 322, 2, 190, grey(221, 0.23));
    }
    for (let y of [368, 378, 430]) rect(0, y, w, 3, grey(208, 0.17));
    gradient(0, 0, w, h, [grey(5, 0.6), grey(5, 0.13), grey(4, 0.3), grey(4, 0.52)]);
  }
  gradient(
    0,
    0,
    w,
    h,
    [grey(2, 0.22), grey(22, 0), grey(226, 0.025), grey(213, 0.06), grey(4, 0.11)],
    true
  );
}
panel(0, 0, 1024, 512, (w, h) => reflection(w, h, 'cobalt'));
panel(1024, 0, 1024, 512, (w, h) => reflection(w, h, 'side'));
panel(0, 512, 1024, 512, (w, h) => reflection(w, h, 'entry'));
panel(1024, 512, 512, 512, (w, h) => {
  gradient(0, 0, w, h, ['#abb7bd', '#e4edf1', '#eef6fd', '#bdcdda', '#7a8797']);
  for (let i = 0; i < 24; i++) {
    let x = i * 23;
    ctx.save();
    ctx.translate(x, 0);
    ctx.transform(1, 0, (rand() - 0.5) * 0.024, 1, 0, 0);
    gradient(0, 0, 23, h, [grey(12, 0.12), grey(30, 0.009), grey(231, 0.15), grey(3, 0.12)], true);
    ctx.restore();
  }
  gradient(
    0,
    0,
    w,
    h,
    [grey(0, 0.23), grey(0, 0.07), grey(255, 0.02), grey(0, 0.04), grey(0, 0.18)],
    true
  );
  rect(0, 486, w, 26, grey(14, 0.1));
});
function tiles(w, h, nx, ny, width, dark) {
  rect(0, 0, w, h, grey(dark, 1));
  const sx = w / nx,
    sy = h / ny;
  for (let j = 0; j < ny; j++)
    for (let i = 0; i < nx; i++) {
      let tile = 230 + Math.floor(21 * rand()),
        x = i * sx + width * 0.5,
        y = j * sy + width * 0.5;
      rect(x, y, sx - width, sy - width, grey(tile, 1));
      rect(x, y, sx - width, 0.86, grey(255, 0.83));
      rect(x, y, 0.98, sy - width, grey(255, 0.69));
      rect(x, y + sy - width - 1, sx - width, 0.96, grey(85, 0.24));
      for (let k = 0; k < sx / 16; k++) {
        gradient(x + rand() * (sx - 8), y, 2 + rand() * 5, sy * 0.74 * rand(), [
          grey(54, 0.043),
          grey(54, 0.013),
          grey(54, 0),
        ]);
      }
    }
}
panel(1536, 512, 512, 512, (w, h) => tiles(w, h, 27, 25, 1.22, 132));
panel(0, 1024, 512, 512, (w, h) => {
  rect(0, 0, w, h, '#f3f3f2');
  for (let i = 0; i < 314; i++) {
    gradient(rand() * w, 0, rand() * 6, rand() * h, [grey(20, 0.049), grey(94, 0.018), grey(40, 0)]);
  }
  gradient(0, 0, w, h, [grey(20, 0.11), grey(20, 0.02), grey(20, 0.01), grey(20, 0.025), grey(3, 0.1)]);
});
panel(512, 1024, 512, 512, (w, h) => tiles(w, h, 9, 7, 1.34, 136));
function hedge(w, h, maroon) {
  rect(0, 0, w, h, maroon ? '#3b3027' : '#294124');
  const greens = ['#51632f', '#657537', '#556533', '#84954a', '#a1ac56', '#36451e', '#718833'];
  const reds = ['#7f3c41', '#844649', '#653c3b', '#62342b', '#665131', '#54452f', '#9d5c51'];
  for (let j = 0; j < 620; j++) {
    let u = rand() * w,
      v = rand() * h,
      c = pick(maroon ? reds : greens);
    for (let i = 0; i < 58; i++) {
      let t = rand() * 6.28,
        r = rand() * 29,
        x = u + Math.sin(t) * r,
        y = v + Math.cos(t) * r;
      foliage(x, y + 1, 6, 3.2, 'rgba(15,21,4,.38)');
      foliage(x, y, 4.5 + rand() * 2, 2 + rand(), rand() > 0.36 ? c : pick(greens));
      if (i % 4 === 0) foliage(x - 0.5, y - 0.7, 3.2, 1.3, 'rgba(245,245,177,.19)');
      if (maroon && rand() < 0.023) foliage(x, y, 4, 3, pick(['#b76a72', '#bd635c', '#edbdbe']));
    }
  }
}
panel(1024, 1024, 512, 512, (w, h) => hedge(w, h, false));
panel(1536, 1024, 512, 512, (w, h) => hedge(w, h, true));
// Rolled roof membrane. Long laps run with the slope, with staggered butt
// joints across it, occasional replacement strips and mineral bleaching.
panel(0, 1536, 1024, 512, (w, h) => {
  rect(0, 0, w, h, '#e6e6e3');
  for (let i = 0; i < 32; i++) {
    const x = 32 * i;
    rect(x, 0, 32, h, grey(45, 0.035 + rand() * 0.083));
    gradient(x, 0, 32, h, [grey(25, 0.19), grey(165, 0.02), grey(210, 0.01), grey(255, 0.22)], true);
    const cut = 65 + Math.floor(rand() * 325);
    rect(x, cut, 32, 2, grey(52, 0.34));
    rect(x, cut + 2, 32, 1, grey(252, 0.37));
    if (rand() < 0.32) rect(x, cut + 4, 32, 92 + rand() * 136, grey(253, 0.42));
    rect(x, 0, 1.1, h, grey(20, 0.18));
    rect(x + 1.3, 0, 1.6, h, grey(255, 0.24));
    for (let j = 0; j < 20; j++) {
      gradient(x + rand() * 27, rand() * h, rand() * 3, 40 + rand() * 148, [
        grey(40, 0),
        grey(45, 0.126),
        grey(30, 0),
      ]);
    }
  }
  for (let j = 0; j < 183; j++) {
    const x = rand() * w,
      y = rand() * h,
      greyVal = rand() < 0.64 ? 255 : 53;
    for (let i = 0; i < 34; i++) {
      const t = rand() * Math.PI * 2,
        r = rand() * 23;
      ctx.beginPath();
      ctx.ellipse(
        x + r * Math.cos(t),
        y + 1.43 * r * Math.sin(t),
        1 + rand() * 6,
        1 + rand() * 11,
        0,
        0,
        6.2832
      );
      ctx.fillStyle = grey(greyVal, rand() * 0.15);
      ctx.fill();
    }
  }
  gradient(0, 0, w, h, [grey(15, 0.2), grey(24, 0.04), grey(255, 0.02), grey(26, 0.04), grey(15, 0.12)]);
});
// Worn mineral flecks for the painted activity court and the light service roofs.
panel(1024, 1536, 512, 512, (w, h) => {
  rect(0, 0, w, h, '#f0f0ef');
  for (let i = 0; i < 14600; i++) {
    const x = rand() * w,
      y = rand() * h;
    rect(x, y, rand() * 4, rand() * 4, grey(rand() < 0.7 ? 42 : 250, rand() * 0.21));
  }
  gradient(
    0,
    0,
    w,
    h,
    [grey(4, 0.12), grey(103, 0.02), grey(160, 0.0), grey(51, 0.03), grey(60, 0.07)],
    true
  );
});
panel(1536, 1536, 512, 512, (w, h) => {
  rect(0, 0, w, h, '#eaebe8');
  for (let j = 0; j < 33; j++)
    for (let i = 0; i < 33; i++) {
      ctx.beginPath();
      ctx.arc(8 + 16 * i, 8 + 16 * j, 4.1, 0, 6.283);
      ctx.fillStyle = '#48494c';
      ctx.fill();
    }
});
// Small grains and large staining use independent, repeatable noise bands.
const page = ctx.getImageData(0, 0, 2048, 2048);
const noise = new Float32Array(2048 * 2048);
for (const [s, strength] of [
  [1, 17],
  [3, 9],
  [11, 8],
  [29, 7],
  [103, 7],
  [264, 5],
]) {
  const stride = Math.ceil(2048 / s) + 1;
  const field = Float32Array.from({ length: stride * stride }, () => strength * (rand() - 0.5));
  for (let y = 0; y < 2048; y++) {
    const oy = Math.floor(y / s) * stride,
      dy = (y % s) / s;
    for (let x = 0; x < 2048; x++) {
      const i = oy + Math.floor(x / s),
        d = (x % s) / s;
      noise[y * 2048 + x] +=
        (field[i] * (1 - d) + field[i + 1] * d) * (1 - dy) +
        (field[i + stride] * (1 - d) + field[i + stride + 1] * d) * dy;
    }
  }
}
for (let j = 0; j < noise.length; j++) {
  const v = noise[j] * (j < 512 * 2048 ? 0.36 : j < 1024 * 2048 && j % 2048 < 1536 ? 0.44 : 1);
  for (let k = j * 4; k < j * 4 + 3; k++) page.data[k] += v;
}
ctx.putImageData(page, 0, 0);
fs.writeFileSync(path.join(__dirname, '../../Play/art/landmark.jpg'), canvas.toBuffer('image/jpeg', 95));
