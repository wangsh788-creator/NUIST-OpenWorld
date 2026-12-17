// Compile multilingual 3D sign boards, all local and deterministic.
const fs = require('fs'),
  path = require('path');
const root = path.join(__dirname, '..'),
  { chromium } = require(path.join(root, '.work', 'tools', 'node_modules', 'playwright-core'));
(async () => {
  const data = ['campus', 'transit'].flatMap(
    (k) => JSON.parse(fs.readFileSync(path.join(root, 'Play', 'assets', k + '.json'), 'utf8')).signs
  );
  // 校后勤的宿舍清单使用“文园13栋”。地图中的原始标注单独保留。
  for (const row of data) if (row[7] === 'campus' && row[0] === '文苑13栋') row[0] = '文园13栋';
  const codes = [],
    indices = data.map((a) => {
      let key = JSON.stringify([a[0], a[7], a[8], Math.round((a[4] / a[5]) * 2) / 2]);
      if (!codes.includes(key)) codes.push(key);
      return codes.indexOf(key);
    });
  const browser = await chromium.launch({ channel: 'msedge', headless: true });
  try {
    const page = await browser.newPage();
    const tex = await page.evaluate((codes) => {
      const w = 512,
        h = 128,
        N = 8;
      const c = document.createElement('canvas');
      c.width = w * N;
      c.height = h * Math.ceil(codes.length / N);
      const g = c.getContext('2d');
      g.textAlign = 'center';
      g.textBaseline = 'middle';
      g.imageSmoothingQuality = 'high';
      for (let i = 0; i < codes.length; i++) {
        const [main, kind, sub, ratio] = JSON.parse(codes[i]);
        g.save();
        g.translate((i % N) * w, Math.floor(i / N) * h);
        const ink = kind == 'gate' ? '#f5d49e' : '#fafcf9',
          metro = kind == 'metro',
          exit = kind == 'exit';
        g.fillStyle = metro
          ? '#163d50'
          : exit
            ? '#142f39'
            : kind == 'gate'
              ? '#573634'
              : kind == 'road'
                ? '#1c516b'
                : '#18364e';
        g.fillRect(0, 0, w, h);
        g.fillStyle = metro ? '#ed9838' : exit ? '#f7cb47' : kind == 'campus' ? '#caad72' : '#e9eadd';
        if (metro) g.fillRect(0, 0, w, 14);
        else {
          g.fillRect(6, h - 9, w - 12, 3);
          g.fillRect(6, 6, w - 12, 2);
        }
        function title(s, sz, y, font, col) {
          g.save();
          g.fillStyle = col;
          g.font = 'bold ' + sz + 'px ' + font;
          g.translate(w / 2, y);
          g.scale(Math.min((w - 34) / Math.max(1, g.measureText(s).width), w / h / (ratio || 5)), 1);
          g.fillText(s, 0, 0);
          g.restore();
        }
        if (kind === 'wenda') {
          // Use the 512 px edge for the long vertical lines. stage.signs()
          // applies the matching quarter turn to just these four boards.
          g.fillStyle = '#193251';
          g.fillRect(0, 0, w, h);
          g.translate(w, 0);
          g.rotate(Math.PI / 2);
          const columns = main.split('|'),
            space = columns.length === 3 ? 32 : 38;
          g.fillStyle = '#eef3ee';
          g.font = 'bold 44px "Microsoft YaHei UI","Microsoft YaHei"';
          for (let j = 0; j < columns.length; j++) {
            g.save();
            g.translate(h / 2 + space * ((columns.length - 1) / 2 - j), 0);
            g.scale(((h / w) * 1.42) / 0.724, 1); // square glyphs on the 0.724 × 1.42 m panel
            Array.from(columns[j]).forEach((ch, k) => g.fillText(ch, 0, 36 + k * 48));
            g.restore();
          }
          g.restore();
          continue;
        }
        if (kind === 'coffee') {
          g.fillStyle = '#302a2a';
          g.fillRect(0, 0, w, h);
          if (main === '德克士') {
            g.fillStyle = '#78c437';
            g.beginPath();
            g.roundRect(18, 18, 89, 92, 22);
            g.fill();
            g.save();
            g.translate(51, 1);
            title(main, 72, 64, '"Microsoft YaHei UI","Microsoft YaHei"', '#f2f8f1');
            g.restore();
            g.fillStyle = '#ffffff';
            g.font = 'bold 71px Arial';
            g.fillText('D', 62, 69);
          } else if (main === 'luckin coffee') {
            title(main, 59, 47, 'Arial', '#f5f4ee');
            title('瑞 幸 咖 啡', 26, 99, '"Microsoft YaHei UI","Microsoft YaHei"', '#e1e4df');
          } else {
            title(main, 53, 48, '"Microsoft YaHei UI","Microsoft YaHei"', '#e5f2ec');
            title('0 糖   0 脂   0 卡', 24, 98, '"Microsoft YaHei"', '#c5d6cb');
          }
          g.restore();
          continue;
        }
        if (kind === 'qinyuan') {
          // Brushed aluminium over the glazed shared entry, lit from below.
          const silver = g.createLinearGradient(0, 0, 0, h);
          silver.addColorStop(0, '#b4c1bb');
          silver.addColorStop(0.52, '#e6e7d8');
          silver.addColorStop(1, '#c1cdc0');
          g.fillStyle = silver;
          g.fillRect(0, 0, w, h);
          title(main, 81, 64, '"Microsoft YaHei UI","Microsoft YaHei"', '#214665');
          g.restore();
          continue;
        }
        title(
          main,
          sub ? 58 : 68,
          sub ? 56 : 65,
          '"Microsoft YaHei UI","Microsoft YaHei"',
          exit ? '#ffcd49' : ink
        );
        if (sub)
          title(
            sub,
            23,
            99,
            'Arial,"Microsoft YaHei"',
            exit ? '#fff4ce' : metro ? '#ffc77f' : '#c9dae1'
          );
        g.restore();
      }
      return [c.toDataURL('image/png').split(',')[1], c.height];
    }, codes);
    fs.writeFileSync(path.join(root, 'Play', 'art', 'signboard.png'), Buffer.from(tex[0], 'base64'));
    fs.writeFileSync(path.join(root, '.work', 'boards.json'), JSON.stringify([indices, tex[1]]));
    console.log(data.length, 'boards /', codes.length, 'atlas regions / 4096 x', tex[1]);
  } finally {
    await browser.close();
  }
})();
