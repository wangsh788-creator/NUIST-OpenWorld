// This canvas owns city.jpg only. Campus atlases share a UV layout with
// tools/facade_skin.py. Rebuild those with python -B tools/facade_textures.py.
// Run in a blank local canvas as part of the build, no network at runtime.
const fs = require('fs'),
  path = require('path');
const root = path.join(__dirname, '..'),
  { chromium } = require(path.join(root, '.work', 'tools', 'node_modules', 'playwright-core'));
(async () => {
  const b = await chromium.launch({ channel: 'msedge', headless: true });
  try {
    const page = await b.newPage();
    for (const key of ['city']) {
      const data = await page.evaluate((key) => {
        const c = document.createElement('canvas');
        c.width = 1536;
        c.height = 1152;
        const g = c.getContext('2d');
        let seed = 219;
        function rand() {
          seed = (1664525 * seed + 1013904223) >>> 0;
          return seed / 4294967296;
        }
        const one = (a) => a[Math.floor(rand() * a.length)];
        const rect = (x, y, w, h, c) => {
          g.fillStyle = c;
          g.fillRect(x, y, w, h);
        };
        const grd = (x, y, h, ...a) => {
          let p = g.createLinearGradient(x, y, x + 8, y + h);
          a.forEach((v, i) => p.addColorStop(i / (a.length - 1), v));
          return p;
        };
        const wall = key == 'city' ? '#dfdedc' : key == 'dorm' ? '#e7e3da' : '#e6e7e5';
        function windowPane(x, y, w, h, n) {
          rect(x - 6, y - 6, w + 12, h + 14, '#a5a499');
          rect(x - 5, y - 5, w + 8, h + 11, '#666361');
          rect(x, y, w, h, '#3e4748');
          let light = rand() > 0.74;
          for (let i = 0; i < n; i++) {
            let a = x + 5 + (i * (w - 5)) / n,
              b = (w - 5) / n - 5;
            rect(
              a,
              y + 4,
              b,
              h - 8,
              grd(
                a,
                y,
                h,
                one(['#71848c', '#889ca5', '#798991', '#647984']),
                '#476171',
                '#263b43',
                '#455864'
              )
            );
            rect(a + 3, y + 8, 1, h - 22, '#8399a2');
            if (rand() > 0.37) {
              let t = one(['#9ba3a4', '#839699', '#adada7', '#6d787d', '#949391']);
              let height = rand() > 0.3 ? Math.floor(h * rand() * 0.75) : h - 13;
              rect(a + 2, y + 6, b - 4, height, t);
              for (let u = 9; u < height; u += 4) rect(a + 2, y + 3 + u, b - 4, 1, '#11182432');
            }
            rect(a, y + 4, b, 7, '#00000030');
            rect(a + 1, y + 4, 4, h - 8, '#080e1433');
            rect(a + 5, y + 5, b - 10, 2, '#e7eff136');
            if (light && rand() < 0.45) rect(a + 9, y + 20, b - 19, 4, '#dddaca');
          }
          rect(x, y + h * 0.3, w, 6, '#39474a');
          rect(x, y + h * 0.3, w, 1, '#859598');
          rect(x - 7, y + h + 4, w + 17, 4, '#f3f2ee');
          rect(x - 8, y + h + 9, w + 18, 7, '#747875');
          rect(x - 9, y + h + 16, w + 20, 12, grd(x, y + h + 16, 12, '#16151533', '#29292a00'));
        }
        function ac(x, y) {
          rect(x + 5, y + 5, 90, 52, '#17202467');
          rect(x, y, 90, 54, '#a4a4a1');
          rect(x + 1, y, 88, 49, '#d4d5d3');
          g.fillStyle = '#6b7072';
          g.beginPath();
          g.arc(x + 28, y + 24, 21, 0, 2 * Math.PI);
          g.fill();
          for (let i = 0; i < 14; i++) rect(x + 6, y + 4 + 3 * i, 44, 1, '#dedfde');
          rect(x + 57, y + 7, 18, 6, '#687d8d');
        }
        for (let y = 0; y < 3; y++)
          for (let x = 0; x < 4; x++) {
            g.save();
            g.translate(x * 384, y * 384);
            rect(0, 0, 384, 384, wall);
            for (let i = 0; i < 384; i += 32) {
              rect(0, i, 384, 1, '#1e2b3312');
              for (let j = 0; j < 384; j += 48) rect(j, i, 1, 32, '#34434b12');
            }
            if (key == 'dorm') {
              rect(19, 16, 346, 323, '#6c716f');
              rect(22, 20, 338, 317, grd(10, 0, 340, '#40494d', '#aaa9a3', '#d7d5c9'));
              rect(24, 25, 35, 310, grd(10, 0, 310, '#4a4948', '#bbbab1'));
              windowPane(69, 52, 113, 248, 2);
              windowPane(204, 52, 129, 161, 2);
              if (rand() > 0.24) ac(228, 240);
              rect(14, 227, 356, 10, '#323d40');
              for (let i = 19; i < 366; i += 13) rect(i, 232, 4, 118, '#444b4e');
              rect(16, 305, 352, 51, '#b3b3ae');
              rect(16, 311, 352, 28, '#aca99e');
              rect(12, 337, 360, 18, '#e2e0d9');
              rect(0, 355, 384, 22, grd(0, 355, 22, '#181e244d', '#25282900'));
            } else if (key == 'office') {
              windowPane(18, 36, 348, 241, 4);
              rect(0, 309, 384, 39, '#cbcdca');
              rect(0, 347, 384, 8, '#f1f3ee');
              rect(0, 355, 384, 29, grd(2, 355, 29, '#2a333f66', '#2228280a'));
              rect(0, 0, 8, 384, '#caccca');
            } else if (key == 'college') {
              windowPane(47, 54, 290, 195, 3);
              rect(0, 288, 384, 62, '#c0b6a8');
              rect(0, 350, 384, 9, '#e7e4d9');
              rect(0, 359, 384, 25, grd(2, 359, 25, '#2c353d50', '#2d353d00'));
              rect(9, 0, 16, 384, '#e1ded3');
              rect(24, 0, 7, 384, '#332b231d');
              if (rand() > 0.58) ac(240, 275);
            } else {
              if (x == 2) {
                rect(0, 0, 384, 384, '#c1c3c1');
                windowPane(41, 33, 309, 270, 4);
                rect(11, 231, 362, 106, '#647681ad');
                rect(5, 224, 374, 8, '#c5c8c3');
                for (let j = 10; j < 374; j += 44) rect(j, 232, 4, 103, '#454e56');
              } else {
                windowPane(69, 57, 236, 181, 3);
                if (rand() > 0.3) ac(237, 256);
              }
              rect(0, 353, 384, 4, '#777670');
              rect(0, 359, 384, 17, '#d0cfcb');
            }
            rect(0, 0, 384, 19, grd(0, 0, 19, '#2b282731', '#23222200'));
            g.restore();
          }
        let img = g.getImageData(0, 0, c.width, c.height),
          d = img.data;
        for (let i = 0; i < d.length; i += 4) {
          let n = (rand() + rand() + rand() - 1.5) * 9;
          for (let k = 0; k < 3; k++) d[i + k] += n;
        }
        g.putImageData(img, 0, 0);
        return c.toDataURL('image/jpeg', 0.88).split(',')[1];
      }, key);
      fs.writeFileSync(path.join(root, 'Play', 'art', key + '.jpg'), Buffer.from(data, 'base64'));
    }
  } finally {
    await b.close();
  }
})();
