// Offline texture renderer. Prepare the geometry with python tools/cartography.py.
// No labels or UI are baked into the north-up raster. All lengths below are metres.
'use strict';
const fs = require('fs'),
  path = require('path');
const root = path.join(__dirname, '..'),
  work = path.join(root, '.work');
const { chromium } = require(path.join(work, 'tools', 'node_modules', 'playwright-core'));
// Chromium emits many tiny IDAT chunks at fast compression. Repackage their
// unmodified scanlines as one lossless stream, preserving every non-image chunk.
function packTexture(png) {
  const zlib = require('node:zlib');
  if (typeof zlib.crc32 !== 'function') return png;
  let at = 8,
    first = -1,
    last = -1;
  const streams = [];
  while (at + 12 <= png.length) {
    const n = png.readUInt32BE(at),
      tag = png.toString('ascii', at + 4, at + 8);
    if (tag === 'IDAT') {
      if (first < 0) first = at;
      if (last >= 0 && last !== at) return png;
      last = at + n + 12;
      streams.push(png.subarray(at + 8, at + 8 + n));
    }
    at += 12 + n;
  }
  if (first < 0 || at !== png.length) throw Error('Invalid canvas export');
  const raw = zlib.inflateSync(Buffer.concat(streams));
  const idat = zlib.deflateSync(raw, { level: 6 });
  const chunk = Buffer.allocUnsafe(idat.length + 12);
  chunk.writeUInt32BE(idat.length, 0);
  chunk.write('IDAT', 4);
  idat.copy(chunk, 8);
  chunk.writeUInt32BE(zlib.crc32(chunk.subarray(4, -4)), chunk.length - 4);
  return Buffer.concat([png.subarray(0, first), chunk, png.subarray(last)]);
}
async function render(d) {
  const [xmin, zmin, xmax, zmax] = d.bounds,
    W = xmax - xmin,
    H = zmax - zmin;
  if (W !== 4096 || H !== 3072 || xmin !== -3620 || zmin !== -1200)
    throw Error('Unexpected map bounds');
  const canvas = document.createElement('canvas');
  canvas.width = W;
  canvas.height = H;
  const c = canvas.getContext('2d', { alpha: false, willReadFrequently: true });
  c.translate(-xmin, -zmin);
  c.lineJoin = 'round';
  c.lineCap = 'round';
  function path(pts, close = false, q = new Path2D()) {
    if (!pts.length) return q;
    q.moveTo(pts[0][0], pts[0][1]);
    for (let i = 1; i < pts.length; i++) q.lineTo(pts[i][0], pts[i][1]);
    if (close) q.closePath();
    return q;
  }
  function poly(loops) {
    const p = new Path2D();
    for (const a of loops) path(a, true, p);
    return p;
  }
  function rect(x, y, w, h) {
    const q = new Path2D();
    q.rect(x - w / 2, y - h / 2, w, h);
    return q;
  }
  function arc(x, y, r, a = 0, b = 2 * Math.PI) {
    const p = new Path2D();
    p.arc(x, y, r, a, b);
    return p;
  }
  function fill(p, col) {
    c.fillStyle = col;
    c.fill(p, 'evenodd');
  }
  function edge(p, col, width = 1, dash = []) {
    c.strokeStyle = col;
    c.lineWidth = width;
    c.setLineDash(dash);
    c.stroke(p);
  }
  function paint(p, col, line, width = 1) {
    fill(p, col);
    if (line) edge(p, line, width);
  }
  function local(x, y, a, f) {
    c.save();
    c.translate(x, y);
    c.rotate(a);
    f();
    c.restore();
  }
  function clip(p, f) {
    c.save();
    c.clip(p, 'evenodd');
    f();
    c.restore();
  }
  function hatch(size, color, thickness = 1) {
    const tile = document.createElement('canvas');
    tile.width = tile.height = size;
    const ctx = tile.getContext('2d');
    ctx.strokeStyle = color;
    ctx.lineWidth = thickness;
    ctx.beginPath();
    for (const u of [-size, 0, size]) {
      ctx.moveTo(u, size);
      ctx.lineTo(u + size, 0);
    }
    ctx.stroke();
    return c.createPattern(tile, 'repeat');
  }
  // Land parcels and a low-contrast cadastral grid below all navigation layers.
  const ground = c.createLinearGradient(xmin, zmax, xmax, zmin);
  ground.addColorStop(0, '#0d1e2e');
  ground.addColorStop(0.46, '#102238');
  ground.addColorStop(1, '#0f1f32');
  fill(rect((xmin + xmax) / 2, (zmin + zmax) / 2, W, H), ground);
  const industry = hatch(20, '#99c8d30c', 1.7),
    works = hatch(12, '#92a7bb17', 1.3);
  const forest = hatch(13, '#83d5aa08', 1.1);
  for (const [k, p] of d.regions) {
    if (['wood', 'forest', 'park'].includes(k)) continue;
    const shape = poly(p);
    paint(
      shape,
      {
        residential: '#1b3145',
        civic: '#243e50',
        industrial: '#15283b',
        construction: '#182a3e',
        commercial: '#213749',
      }[k] || '#1a3042',
      '#0e2135',
      2.6
    );
    if (k === 'industrial' || k === 'construction') fill(shape, k === 'industrial' ? industry : works);
  }
  for (let i = -3600; i < 1900; i += 100) {
    const major = i % 500 === 0,
      tone = major ? '#7bacc129' : '#7bacc11e',
      width = major ? 1.65 : 0.87;
    if (i <= xmax)
      edge(
        path([
          [i, zmin],
          [i, zmax],
        ]),
        tone,
        width
      );
    if (i >= zmin)
      edge(
        path([
          [xmin, i],
          [xmax, i],
        ]),
        tone,
        width
      );
  }
  // Campus boundaries are the true university outlines, including its street crossings.
  for (const p of d.campus) {
    const a = poly(p);
    edge(a, '#091b2a', 17);
    edge(a, '#358f9690', 8);
    paint(a, '#20474e', '#74b6ac', 2.5);
  }
  for (const [k, p, inCampus] of d.regions) {
    if (!['wood', 'park', 'forest'].includes(k)) continue;
    const a = poly(p);
    const col = k === 'wood' ? '#0c3338' : inCampus ? '#216052' : '#15453f';
    paint(a, col, inCampus ? '#367361' : '#1a514c', 1.5);
    fill(a, forest);
  }
  for (const [k, shapes] of d.contours)
    for (const s of shapes) edge(poly(s), k % 4 ? '#57a3943b' : '#65aa985a', k % 4 ? 1.1 : 1.7);
  // Roadside trees use the same planting data as the simulation.
  const greens = ['#2b6759c4', '#296658d6', '#377764aa', '#1e514eab', '#21445173'];
  const crowns = greens.map(() => new Path2D());
  for (const [x, y, r, wood] of d.trees) {
    const seed = Math.abs(Math.round(x * 17 + y * 7));
    if (!wood && seed % 4 !== 0) continue;
    const radius = Math.min(4.8, 1.4 + 7.2 * r) * (wood ? 1 : 0.84);
    let p = crowns[wood ? seed % 4 : 4];
    p.moveTo(x + radius, y);
    p.arc(x, y, radius, 0, Math.PI * 2);
  }
  crowns.forEach((p, i) => {
    c.fillStyle = greens[i];
    c.fill(p);
  });
  for (const [line, w] of d.river) {
    const a = path(line);
    edge(a, '#0c3047', w + 5);
    edge(a, '#237aaa', w + 2);
  }
  for (const [p, r1, r2] of d.water) {
    const a = poly(p);
    edge(a, '#091e35', 6);
    paint(a, '#156495', '#439ac0', 2.1);
    for (const ring of r1) paint(poly(ring), '#155780', '#2b81a2', 0.9);
    for (const ring of r2) paint(poly(ring), '#114b72', '#338db069', 1);
  }
  for (const [p, [x, y, l, w, a]] of d.parking) {
    const pg = poly(p);
    paint(pg, '#345362', '#4e7277', 0.95);
    clip(pg, () =>
      local(x, y, a, () => {
        for (let k = -l / 2 + 2; k < l / 2; k += 3.75) {
          for (const sign of [-1, 1])
            edge(
              path([
                [k, (sign * w) / 2],
                [k, sign * (w / 2 - 5.5)],
              ]),
              '#668d91',
              0.78
            );
        }
      })
    );
  }
  for (const a of d.plaza) paint(poly(a), '#547578', '#79a39f', 1);
  if (d.westLawn?.length) paint(poly(d.westLawn), '#366e51', '#abbd94', 1.15);
  for (const a of d.platform) paint(poly(a), '#779395', '#a7bdb2', 1.15);
  // Athletics grounds. Lane edges follow the curved pitch polygon, field lines
  // and court grids are laid out in each pitch's own rotated coordinate frame.
  for (const [kind, points, [x, y, len, wid, angle], rings] of d.pitch) {
    const p = poly(points);
    if (kind === 'track') {
      paint(p, '#be7557', '#e5b286', 1.6);
      for (const q of rings) edge(poly(q), '#f2bd95bf', 0.9);
      if (rings.length) paint(poly(rings.at(-1)), '#408067', '#edba8b', 1.4);
      continue;
    }
    if (kind === 'stadium') {
      paint(p, '#ac6d51', '#dfa778', 1.5);
      continue;
    }
    if (kind === 'athletics') {
      paint(p, '#c9825a', '#e4b48e', 1);
      continue;
    }
    if (kind === 'soccer') {
      paint(p, '#388067', '#bbd2ac', 1.35);
      clip(p, () =>
        local(x, y, angle, () => {
          const l = len - 4,
            w = wid - 4,
            b = '#e1e6cb';
          for (let u = -l / 2; u < l / 2; u += l / 5) fill(rect(u + l / 20, 0, l / 10, w), '#d2edd811');
          edge(rect(0, 0, l, w), b, 1);
          edge(
            path([
              [0, -w / 2],
              [0, w / 2],
            ]),
            b,
            1
          );
          edge(arc(0, 0, w * 0.138), b, 1);
          for (const s of [-1, 1]) {
            edge(rect(s * l * 0.425, 0, l * 0.15, w * 0.59), b, 0.95);
            edge(rect(s * l * 0.474, 0, l * 0.052, w * 0.26), b, 0.85);
          }
        })
      );
      continue;
    }
    const tennis = kind === 'tennis';
    const net = tennis || kind === 'volleyball' || kind === 'beachvolleyball';
    paint(p, tennis ? '#386b93' : net ? '#427e76' : '#a46750', tennis ? '#76b1cc' : net ? '#73a698' : '#ca906e', 1.3);
    clip(p, () =>
      local(x, y, angle, () => {
        const n = Math.max(1, Math.round(len / 32)),
          m = Math.max(1, Math.round(wid / 19));
        const l = len / n - 2.6,
          w = wid / m - 2.4;
        for (let i = 0; i < n; i++)
          for (let j = 0; j < m; j++)
            local(((i - (n - 1) / 2) * len) / n, ((j - (m - 1) / 2) * wid) / m, 0, () => {
              const line = '#f3dac2bd';
              edge(rect(0, 0, l, w), line, 0.86);
              edge(
                path([
                  [0, -w / 2],
                  [0, w / 2],
                ]),
                line,
                0.87
              );
              if (net) edge(rect(0, 0, l * 0.62, w * 0.8), line, 0.71);
              else {
                edge(arc(0, 0, Math.min(l, w) * 0.13), line, 0.76);
                for (const s of [-1, 1]) edge(rect(s * l * 0.41, 0, l * 0.18, w * 0.36), line, 0.71);
              }
            });
      })
    );
  }
  // External railways have a subdued sleeper pattern. S8 receives its own layer.
  for (const v of d.rail) {
    const p = path(v);
    edge(p, '#071827', 7.7);
    edge(p, '#556f7c', 3.6);
    edge(p, '#1b3448', 2.8, [7, 6]);
  }
  function shells(items, school) {
    const all = items.map(([p, h, landmark, inset]) => [poly(p), h, landmark, inset]);
    for (const [q, h] of all) {
      const depth = (school ? 0.9 : 0.7) + Math.min(5, h * 0.103);
      local(depth * 0.68, depth, 0, () => paint(q, '#081a29a6', '#081a29a6', 2.8));
    }
    for (const [q, h, key, inset] of all) {
      const roof = school
        ? key
          ? '#d6cab3'
          : h > 16
            ? '#b7b9b1'
            : '#a9afac'
        : h > 26
          ? '#385367'
          : h > 9
            ? '#324c60'
            : '#284358';
      edge(q, school ? '#102836' : '#102637', school ? 3.5 : 2.1);
      paint(q, roof, school ? (key ? '#fff0ce' : '#e4e2cf') : '#526e7d', school ? 1.3 : 0.8);
      for (const r of inset) edge(poly(r), key ? '#b8a987' : '#939e97', 0.9);
    }
  }
  shells(d.houses, false);
  // Draw drive and walk networks in passes so junctions have clean continuities.
  const streets = d.road
    .map(([g, w, k, inside, layer, steps]) => {
      const campus = !!inside;
      const width =
        k === 0
          ? Math.max(campus ? 3.6 : 2.45, w * 0.96)
          : Math.max(w + 1.35, [0, 6.4, 9.5, 11.8, 14.6][k]);
      const tone = campus
        ? k === 0
          ? '#a1ccc8'
          : w >= 9
            ? '#fff4d3'
            : '#f9f6e5'
        : ['#486779', '#638495', '#87a4ad', '#9eb7bf', '#c0cfd0'][k];
      return { q: path(g), w: width, k, campus, tone, layer, steps };
    })
    .sort((a, b) => a.k - b.k || Number(a.campus) - Number(b.campus));
  for (const group of [
    streets.filter((v) => v.layer < 0),
    streets.filter((v) => v.layer === 0 && v.k === 0),
    streets.filter((v) => v.layer === 0 && v.k > 0),
    streets.filter((v) => v.layer > 0),
  ]) {
    c.lineCap = group[0]?.layer > 0 ? 'butt' : 'round';
    for (const r of group) edge(r.q, r.campus ? '#0b2935' : '#091c2d', r.w + (r.k === 0 ? 1.9 : 4.8));
    c.lineCap = 'round';
    for (const r of group) edge(r.q, r.layer < 0 ? '#6e908e' : r.tone, r.w, r.steps ? [2, 1.2] : []);
    for (const r of group) {
      if (r.k >= 3) edge(r.q, '#3658678c', 1.35, [7, 7]);
      if (r.campus && r.k > 0 && r.w > 10) edge(r.q, '#b69e70ac', 1.1, [6.8, 6.3]);
    }
  }
  for (const [index, p] of d.tunnels.entries()) {
    const [x, y, a, half, slope, width] = p;
    const pr = d.profiles?.find((q) => q.index === index);
    if (pr) {
      const route = path(pr.samples.map((s) => [s[1], s[2]]));
      const stair = pr.type === 'stairs';
      edge(route, '#133749', width * 2 + 0.8);
      edge(route, stair ? '#8cd2cb' : '#f6ca8b', stair ? 2.8 : 4.4, stair ? [1.2, 1.6] : [5.2, 3]);
      for (const s of [pr.samples[0], pr.samples.at(-1)])
        local(s[1], s[2], s[3], () =>
          edge(
            path([
              [0, -width],
              [0, width],
            ]),
            stair ? '#c2eee3' : '#fff4d3',
            1.81
          )
        );
      continue;
    }
    local(x, y, a, () => {
      const core = path([
        [-half, 0],
        [half, 0],
      ]);
      edge(core, '#193948', width > 6 ? 6 : 4);
      edge(core, '#efd5a5', width > 6 ? 3.1 : 2.5, [4.3, 5]);
      for (const sign of [-1, 1])
        edge(
          path([
            [sign * half, -width * 0.61],
            [sign * half, width * 0.61],
          ]),
          '#f1dbb1',
          2.4
        );
    });
  }
  shells(d.school, true);
  for (const [x, y, r] of d.columns)
    paint(arc(x, y, Math.max(1.36, r + 0.5)), '#f6ddb4', '#3a4e51', 0.96);
  // Transit line and station discs. The ring is centered directly on the
  // route's actual stop, independent of the angle of the elevated platform.
  const line = path(d.track);
  for (const v of d.access) {
    const q = path(v),
      last = v.at(-1);
    edge(q, '#162434', 9);
    edge(q, '#ffa660', 4.8);
    paint(arc(last[0], last[1], 4), '#ffad65', '#2e2c30', 1.5);
  }
  edge(line, '#0b2030da', 21.4);
  edge(line, '#753a19', 16.2);
  edge(line, '#ff741d', 13.4);
  edge(line, '#ffb846', 3.8);
  for (const [x, y, yaw] of d.stations) {
    local(x, y, yaw, () => {
      for (const s of [-1, 1])
        edge(
          path([
            [s * 11.7, -47],
            [s * 11.7, 47],
          ]),
          '#ff9840',
          3.8
        );
    });
    paint(arc(x, y, 25.4), '#102638', '#081622', 2);
    paint(arc(x, y, 19.8), '#ff8227', '#ffa144', 1.4);
    paint(arc(x, y, 11.4), '#fff1d0', '#9e4b23', 1.4);
  }
  const png = (source) => source.toDataURL('image/png').split(',')[1];
  const preview = (w, h, x = 0, y = 0, sw = W, sh = H) => {
    const image = document.createElement('canvas');
    image.width = w;
    image.height = h;
    const g = image.getContext('2d', { alpha: false });
    g.imageSmoothingQuality = 'high';
    g.drawImage(canvas, x, y, sw, sh, 0, 0, w, h);
    return png(image);
  };
  const stops = d.stations.map(([x, y]) => {
    const u = x - xmin,
      v = y - zmin;
    const [r, g, b] = c.getImageData(Math.floor(u), Math.floor(v), 1, 1).data;
    if (r < 246 || g < 224 || b < 190) throw Error('Station pixel mismatch');
    return [u, v, [r, g, b]];
  });
  let tested = 0;
  for (const [x, y] of d.track) {
    if (x <= xmin || x >= xmax || y <= zmin || y >= zmax) continue;
    if (d.stations.some(([u, v]) => Math.hypot(x - u, y - v) < 31)) continue;
    const [r, g, b] = c.getImageData(Math.floor(x - xmin), Math.floor(y - zmin), 1, 1).data;
    if (r < 230 || g < 100 || b > 130) throw Error('S8 track alignment failed at ' + [x, y]);
    tested++;
  }
  if (tested < 80) throw Error('S8 geometry incomplete');
  return {
    image: png(canvas),
    small: preview(900, 675),
    core: preview(1350, 735, 380, 1010, 2250, 1225),
    tested,
    gate: preview(890, 750, 1830, 1025, 890, 750),
    stops,
  };
}
(async () => {
  const data = JSON.parse(fs.readFileSync(path.join(work, 'cartography-data.json'), 'utf8'));
  const browser = await chromium.launch({
    channel: 'msedge',
    headless: true,
    args: ['--no-first-run', '--disable-background-networking', '--disable-sync'],
  });
  try {
    const page = await browser.newPage();
    await page.route('**/*', (r) => r.abort());
    const result = await page.evaluate(render, data);
    const file = path.join(root, 'Play', 'art', 'map.png');
    const bytes = packTexture(Buffer.from(result.image, 'base64'));
    if (bytes.readUInt32BE(16) !== 4096 || bytes.readUInt32BE(20) !== 3072)
      throw Error('Raster dimensions changed');
    const temp = path.join(work, 'cartography-map.png');
    fs.writeFileSync(temp, bytes);
    fs.renameSync(temp, file);
    for (const name of ['small', 'core', 'gate'])
      fs.writeFileSync(
        path.join(work, 'cartography-' + name + '.png'),
        Buffer.from(result[name], 'base64')
      );
    console.log(
      file,
      bytes.length,
      'bytes.',
      result.tested,
      'track points checked. S8 stops',
      result.stops
    );
  } finally {
    await browser.close();
  }
})().catch((e) => {
  console.error(e);
  process.exitCode = 1;
});
