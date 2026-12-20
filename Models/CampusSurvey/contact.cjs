// Compose contact sheets from two verified UE review takes. No generated views.
const path = require('node:path');
const { readFileSync } = require('node:fs');
const { chromium } = require('../../.work/tools/node_modules/playwright-core');
const root = path.resolve(__dirname, '../..');
const dest = path.join(root, 'artifacts/CampusLandmarks');
const [oldTake, newTake] = process.argv.slice(2);
if (!oldTake || !newTake) throw Error('Expected the previous and the new capture directories');
const sites = [
  ['大学生活动中心', '西门格栅与玻璃门厅', '彩色内院', 'unionfront', 'unionyard'],
  ['风云剧场', '大礼堂与北侧副厅', '花坛与立体字', 'theatreside', 'theatreclose'],
  ['阅江楼', '东侧柱廊', '沃特福德学院', 'yuegate', 'yuecollege'],
  ['揽江楼', '东门幕墙', '楼间广场', 'laneast', 'lannorth'],
];
function photo(dir, id) {
  const bin = readFileSync(path.resolve(dir, 'survey' + id + '-clean.png'));
  if (bin.readUInt32BE(16) !== 1920 || bin.readUInt32BE(20) !== 1080) throw Error('Wrong size ' + id);
  return '<img src="data:image/png;base64,' + bin.toString('base64') + '" />';
}
const css = `
 * {box-sizing:border-box}
 body {margin:0;background:#f4f3ed;color:#122e30;font-family:"Microsoft YaHei",sans-serif;padding:0 44px 32px}
 header {display:flex;align-items:center;justify-content:space-between;border-bottom:2px solid #0a5754;height:120px}
 header div{display:flex;align-items:center;gap:20px;}
 h1 {font-size:48px;margin:0;letter-spacing:2px;font-weight:700}
 .tag {font:italic 700 30px "Segoe UI";padding:3px 15px 9px 12px;color:#fefff7;background:#0b5d57;border-radius:16px 4px}
 header p {font-size:25px;color:#435957;letter-spacing:2px}
 section{display:grid;grid-template-columns:1fr 1fr;gap:16px;}
 img{display:block;width:100%;height:auto}
 article{padding-top:24px;}
 h2{margin:0 0 15px;display:flex;align-items:baseline;gap:18px;font-size:32px;line-height:41px}
 h2 span{font:600 24px "Segoe UI";color:#08766b;letter-spacing:1px;}
 h2 small{font-weight:400;font-size:23px;color:#4e605c}
 h2 i{font-size:22px;font-weight:500;font-style:normal;letter-spacing:2px;margin-left:auto;color:#51655d}
 h2 em{font-style:normal;color:#08766a;font-weight:700}
 footer{display:flex;justify-content:space-between;font-size:21px;letter-spacing:1px;color:#4a615e;margin-top:28px;padding-top:18px;border-top:1px solid #94aaa3}
 .tiles{gap:2px 20px}
 .tiles h2{margin-bottom:14px;}
`;
function sheet(compare, details) {
  let html =
    '<!doctype html><meta charset="utf-8"><style>' +
    css +
    '</style><header><div><b class="tag">219</b><h1>' +
    (compare ? '四座校园地标的变化' : details ? '从台阶到内院' : '南信大 · 中苑与西苑') +
    '</h1></div><p>宁六路 219 号　 /　UE 5.9 实机画面</p></header>';
  if (!compare) html += '<section class="tiles">';
  sites.forEach(([title, note, detail, key, inside], i) => {
    html +=
      '<article><h2><span>0' +
      (i + 1) +
      '</span>' +
      title +
      '<small>' +
      (details ? detail : note) +
      '</small>' +
      (compare ? '<i>左侧为上一版　 /　<em>右侧为本次更新</em></i>' : '') +
      '</h2>';
    if (compare) html += '<section>' + photo(oldTake, key) + photo(newTake, key) + '</section>';
    else html += photo(newTake, details ? inside : key);
    html += '</article>';
  });
  if (!compare) html += '</section>';
  html +=
    '<footer><span>南京信息工程大学　 ·　非官方校园游戏</span><span>' +
    (compare
      ? '同一机位　 /　人物和车辆随游戏运行变化'
      : '大学生活动中心　 ·　风云剧场　 ·　阅江楼　 ·　揽江楼') +
    '</span></footer>';
  return html;
}
async function main() {
  const browser = await chromium.launch({
    channel: 'chrome',
    headless: true,
    args: ['--disable-background-networking'],
  });
  try {
    const page = await browser.newPage({ viewport: { width: 2024, height: 1280 } });
    await page.route(/^https?:/, (r) => r.abort());
    for (const [compare, details] of [
      [false, false],
      [true, false],
      [false, true],
    ]) {
      await page.setContent(sheet(compare, details));
      const count = await page.evaluate(async () => {
        await document.fonts.ready;
        await Promise.all([...document.images].map((img) => img.decode()));
        if (
          document.documentElement.scrollWidth > innerWidth ||
          [...document.querySelectorAll('h2')].some((h) => h.clientHeight > 52)
        )
          throw Error('Layout overflow');
        return document.images.length;
      });
      const file = compare ? '四处实机对比.jpg' : details ? '从台阶到内院.jpg' : '中苑与西苑.jpg';
      await page.screenshot({ path: path.join(dest, file), fullPage: true, type: 'jpeg', quality: 96 });
      console.log(file, count, 'UE screens');
    }
  } finally {
    await browser.close();
  }
}
main().catch((e) => {
  console.error(String(e).slice(0, 300));
  process.exitCode = 1;
});
