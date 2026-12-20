const fs = require('fs'),
  path = require('path'),
  { pathToFileURL } = require('url');
const { chromium } = require('../../.work/tools/node_modules/playwright-core');
const assert = require('node:assert/strict');
const output = path.resolve(__dirname, '../../artifacts/CampusLandmarks');
const snapshots = process.argv[2];
if (snapshots) fs.mkdirSync(snapshots, { recursive: true });
const file = pathToFileURL(path.join(output, '南信大建筑对照.html')).href;
(async () => {
  const browser = await chromium.launch({
    channel: 'chrome',
    headless: true,
    args: [
      '--enable-unsafe-swiftshader',
      '--disable-background-networking',
      '--no-default-browser-check',
    ],
  });
  try {
    const page = await browser.newPage({ viewport: { width: 1440, height: 900 }, deviceScaleFactor: 1 });
    const errors = [];
    const warnings = [];
    page.on('pageerror', (e) => {
      errors.push(e.message.slice(0, 200));
      console.log('ERR', e.message.slice(0, 200));
    });
    page.on('console', (m) => {
      if (m.type() === 'error') {
        errors.push(m.text().slice(0, 220));
        console.log('ERROR', m.text().slice(0, 220));
      } else if (m.type() === 'warning') warnings.push(m.text().slice(0, 200));
    });
    await page.route(/^https?:/, (route) => route.abort());
    page.setDefaultTimeout(40000);
    await page.goto(file, { timeout: 120000 });
    await page.waitForSelector('#loading', { state: 'hidden', timeout: 90000 });
    const click = async (selector) => page.locator(selector).click();
    const capture = async (name) => {
      if (!snapshots) return;
      await page.evaluate(
        () =>
          new Promise((f) =>
            requestAnimationFrame(() => requestAnimationFrame(() => requestAnimationFrame(f)))
          )
      );
      await page.screenshot({
        path: path.join(snapshots, 'view-' + name + '.jpg'),
        type: 'jpeg',
        quality: 92,
      });
    };
    const tabs = page.locator('#sites button');
    assert.equal(await tabs.count(), 10);
    console.log('Ready', await page.locator('#name').innerText(), await page.locator('#gl').isVisible());
    assert.equal(await page.locator('#gl').isVisible(), true);
    let captures = 0;
    for (let i = 0; i < 10; i++) {
      await tabs.nth(i).click();
      const n = await page.locator('#name').innerText();
      if (i < 4 || i == 9) await capture('site' + i);
      if (i < 4) {
        const angles = page.locator('#angles button');
        assert.equal(await angles.count(), 5);
        for (let j = 1; j < 5; j++) {
          await angles.nth(j).click();
          assert.equal(await angles.nth(j).getAttribute('aria-pressed'), 'true');
          await capture('take' + i + '-' + j);
        }
        await click('#top');
        await capture('top' + i);
        await click('#home');
      } else assert.equal(await page.locator('#angles').isVisible(), false);
      await click('#ref');
      await page.locator('#viewImg').evaluate((img) => img.decode());
      if (i < 4) {
        await page.locator('#mix').waitFor();
        await capture('blend' + i);
        await page.locator('#mix').press('End');
        assert.equal(await page.locator('#blendValue').innerText(), '100%');
        await capture('model' + i);
        await page.locator('#mix').press('Home');
        assert.equal(await page.locator('#blendValue').innerText(), '0%');
        if (i === 2) {
          await click('#switchAir');
          await page.locator('#viewImg').evaluate((img) => img.decode());
          assert.equal(await page.locator('#mix').isVisible(), false);
          await click('#switchAir');
          await page.locator('#viewImg').evaluate((img) => img.decode());
          assert.equal(await page.locator('#mix').isVisible(), true);
        }
      }
      await page.locator('.close').click();
      await click('#split');
      if (i === 1) {
        const b = await page.locator('#line').boundingBox();
        await page.mouse.move(b.x + b.width / 2, b.y + b.height * 0.7);
        await page.mouse.down();
        await page.mouse.move(b.x - 112, b.y + b.height * 0.7, { steps: 3 });
        await page.mouse.up();
        assert(Number(await page.locator('#line').getAttribute('aria-valuenow')) < 49);
        await capture('slide');
      }
      await click('#game');
      const buttons = page.locator('#capturelist button');
      const count = await buttons.count();
      for (let j = 0; j < count; j++) {
        await buttons.nth(j).click();
        const dims = await page.evaluate(async () => {
          const imgs = ['oldImage', 'newImage'].map((id) => document.getElementById(id));
          await Promise.all(imgs.map((i) => i.decode()));
          return imgs.map((i) => [i.naturalWidth, i.naturalHeight]);
        });
        assert(dims.every(([w, h]) => w >= 940 && h > 500));
        captures++;
        if (i === 3 && j === 1) await capture('compare');
      }
      console.log(n, 'pairs', count, await page.locator('#photos a').count());
      await click('#scene');
      await click('#after');
      await click('#top');
      if (i === 3) await capture('roof');
      await click('#home');
    }
    await page.selectOption('#building', { index: 1 });
    await click('#method');
    await page.locator('#fit').waitFor();
    await page.locator('.close').click();
    await tabs.first().click();
    await click('#districtBtn');
    await page.waitForSelector('#jump', { timeout: 110000 });
    for (const q of ['大活', '大礼堂', '阅江楼', '揽江楼', '德克士']) {
      await page.fill('#find', q);
      await page.press('#find', 'Enter');
      const name = await page.locator('#name').innerText();
      console.log('locate', q, name);
      assert.equal(name, { 大活: '大学生活动中心', 大礼堂: '风云剧场' }[q] || q);
      if (q === '揽江楼') await capture('campus');
    }
    assert.equal(await page.locator('#streetView option').count(), 9);
    for (let j = 0; j < 8; j++) {
      await click('#nextStreet');
      assert.equal(await page.locator('#streetView').inputValue(), String(j));
      await capture('street' + j);
    }
    assert(await page.locator('#nextStreet').isDisabled());
    await click('#prevStreet');
    assert.equal(await page.locator('#name').innerText(), '大活西门');
    await page.selectOption('#streetView', '3');
    assert.equal(await page.locator('#name').innerText(), '楼间广场');
    await click('#top');
    await capture('westtop');
    await click('#home');
    await capture('westhome');
    await page.selectOption('#streetView', '');
    assert(await page.locator('#prevStreet').isDisabled());
    console.log('Street views OK');
    await click('#scene');
    await page.setViewportSize({ width: 390, height: 844 });
    await capture('mobile');
    await tabs.nth(3).click();
    await click('#top');
    await capture('top-mobile');
    console.log(
      'OK',
      captures,
      errors.length,
      'errors',
      warnings.length,
      'warnings',
      warnings.slice(0, 2)
    );
    assert.equal(captures, 43);
    assert.equal(errors.length, 0);
  } finally {
    await browser.close();
  }
  // A school computer may have WebGL disabled. Photos and the UE pairs must still work offline.
  const fallback = await chromium.launch({
    channel: 'chrome',
    headless: true,
    args: ['--disable-webgl', '--disable-background-networking'],
  });
  try {
    const page = await fallback.newPage();
    const errors = [];
    page.on('pageerror', (e) => errors.push(e.message));
    await page.route(/^https?:/, (route) => route.abort());
    await page.goto(file, { timeout: 120000 });
    await page.waitForSelector('#loading', { state: 'hidden', timeout: 90000 });
    assert(await page.locator('#scene').isDisabled());
    assert(await page.locator('#districtBtn').isDisabled());
    const tabs = page.locator('#sites button');
    for (let i = 0; i < 10; i++) {
      await tabs.nth(i).click();
      await page.click('#split');
      const w = await page.locator('#newImage').evaluate(async (i) => {
        await i.decode();
        return i.naturalWidth;
      });
      assert(w >= 940);
      await page.click('#ref');
      await page.locator('#viewImg').evaluate((i) => i.decode());
      assert(!(await page.locator('#mix').isVisible()));
      if (i === 2 || i === 3) {
        const button = page.locator('#switchAir');
        const label = await button.innerText();
        await button.click();
        await page.locator('#viewImg').evaluate((i) => i.decode());
        assert.notEqual(label, await button.innerText());
      }
      await page.locator('.close').click();
    }
    assert.equal(errors.length, 0, errors.join(' / '));
    console.log('Fallback OK, 10 sites without WebGL');
  } finally {
    await fallback.close();
  }
})().catch((e) => {
  console.error(String(e).slice(0, 540));
  process.exitCode = 1;
});
