'use strict';
const path = require('node:path'),
  assert = require('node:assert/strict'),
  { pathToFileURL } = require('node:url');
const fs = require('node:fs');
const { chromium } = require(
  require.resolve('playwright-core', { paths: [__dirname, path.resolve(__dirname, '../.work/tools')] })
);
fs.mkdirSync(path.resolve(__dirname, '../.work/screens'), { recursive: true });
const root = path.resolve(__dirname, '..'),
  url = pathToFileURL(path.join(root, 'Review/index.html')).href;
const shots = (name) => path.join(root, '.work/screens/guide-' + name + '.png');
async function run() {
  const browser = await chromium.launch({
    channel: 'msedge',
    headless: true,
    args: [
      '--no-first-run',
      '--disable-background-networking',
      '--mute-audio',
      '--disable-default-apps',
    ],
  });
  try {
    const ctx = await browser.newContext({
        locale: 'zh-CN',
        deviceScaleFactor: 1,
        viewport: { width: 1440, height: 900 },
      }),
      p = await ctx.newPage();
    const failures = [];
    p.on('pageerror', (e) => failures.push(String(e)));
    p.on('console', (m) => {
      if (m.type() === 'error') failures.push(m.text());
    });
    p.on('request', (req) => {
      if (!req.url().startsWith('file:///')) failures.push(req.url());
    });
    p.setDefaultTimeout(12000);
    await p.goto(url, { waitUntil: 'domcontentloaded' });
    await p.waitForFunction(() => document.querySelector('video').readyState >= 3);
    const meta = await p
      .locator('video')
      .evaluate((v) => [v.videoWidth, v.videoHeight, v.duration, v.error?.code || 0]);
    assert.deepEqual(meta, [1920, 1080, 150, 0]);
    const expected = [
      0, 5.5, 18.5, 25.5, 34, 44, 52.5, 62, 71, 76.5, 81, 88, 94.5, 107.5, 116, 122, 127, 131.5, 138,
      144,
    ];
    assert.equal(await p.locator('.chapter').count(), expected.length);
    const count = await p.locator('.card').count();
    assert.equal(count, 18);
    for (const [width, height] of [
      [1440, 900],
      [1920, 1080],
      [1366, 768],
      [1280, 720],
      [1100, 640],
      [768, 1024],
      [390, 844],
      [320, 640],
    ]) {
      await p.setViewportSize({ width, height });
      const bounds = await p.evaluate(() => [
        document.documentElement.scrollWidth,
        document.querySelector('.player').getBoundingClientRect().bottom,
        [...document.querySelectorAll('button')]
          .filter((b) => b.getBoundingClientRect().width && b.scrollWidth > b.clientWidth + 1)
          .map((b) => b.innerText),
      ]);
      assert(bounds[0] <= width + 1, JSON.stringify({ width, bounds }));
      assert(bounds[1] <= height + 2);
      assert.equal(bounds[2].length, 0);
      if ([1440, 390, 1280].includes(width)) await p.screenshot({ path: shots(width) });
      console.log('Viewport', width, height, 'bottom', bounds[1]);
    }
    await p.setViewportSize({ width: 1366, height: 768 });
    await p.locator('#watch').click();
    await p.waitForFunction(
      () =>
        document.querySelector('#watch').hidden && document.querySelector('video').currentTime > 0.08
    );
    await p.locator('video').evaluate((v) => v.pause());
    for (const i of [0, 19, 4, 14, 7, 1, 2, 3, 5, 6, 8, 9, 10, 11, 12, 13, 15, 16, 17, 18]) {
      await p.locator('.chapter').nth(i).click();
      await p.waitForFunction((t) => {
        const v = document.querySelector('video');
        return (
          v.currentTime >= t + 0.08 &&
          v.currentTime < t + 2.9 &&
          v.readyState >= 2 &&
          !v.seeking &&
          !v.paused
        );
      }, expected[i]);
      await p.locator('video').evaluate((v) => v.pause());
      assert(
        await p
          .locator('.chapter')
          .nth(i)
          .evaluate((b) => {
            const rail = b.parentElement.getBoundingClientRect(),
              r = b.getBoundingClientRect();
            return (
              b.getAttribute('aria-current') === 'true' &&
              r.top >= rail.top - 1 &&
              r.bottom <= rail.bottom + 1
            );
          }),
        'Chapter ' + i + ' is not visible / current'
      );
    }
    console.log('20 successful chapter seeks');
    const paths = new Set();
    for (const width of [1366, 390]) {
      await p.setViewportSize({ width, height: width < 500 ? 844 : 768 });
      const total = await p.locator('#filters button').count();
      assert.equal(total, 17);
      for (let k = 0; k < total; k++) {
        await p.locator('#filters button').nth(k).click();
        const loaded = await p.locator('.card img').evaluateAll(async (images) =>
          Promise.all(
            images.map(async (img) => {
              img.loading = 'eager';
              await img.decode();
              return [img.src, img.naturalWidth, img.naturalHeight];
            })
          )
        );
        assert(loaded.length > 2);
        for (const [src, w, h] of loaded) {
          paths.add(src);
          assert.equal(w, 1600);
          assert.equal(h, 900);
        }
        if ([1, 2, 4, 5].includes(k) && width === 1366) await p.screenshot({ path: shots('grid' + k) });
        const title = await p.locator('.card .caption span:last-child').first().innerText();
        await p.locator('.card').first().click();
        await p.locator('dialog[open]').waitFor();
        assert.equal(title, await p.locator('#shotTitle').innerText());
        await p.keyboard.press('ArrowLeft');
        assert.equal(loaded.at(-1)[0], await p.locator('#shot').evaluate((img) => img.src));
        await p.locator('#next').click();
        await p.locator('#shot').evaluate((e) => e.decode());
        assert.equal(title, await p.locator('#shotTitle').innerText());
        if (k === 0) await p.screenshot({ path: shots('zoom' + width) });
        assert(
          await p
            .locator('dialog')
            .evaluate((d) => d.scrollWidth <= d.clientWidth + 1 && d.scrollHeight <= d.clientHeight + 1)
        );
        if (k % 2) await p.keyboard.press('Escape');
        else await p.locator('#close').click();
        await p.locator('dialog[open]').waitFor({ state: 'detached' });
      }
    }
    console.log('Gallery', paths.size, 'distinct images');
    assert.equal(paths.size, 152);
    assert([...paths].every((f) => f.includes('/gallery/') && f.endsWith('.webp')));
    assert.deepEqual(failures, []);
    console.log('GUIDE PASS. All requests local, playback and gallery OK.');
  } finally {
    await browser.close();
  }
}
run().catch((e) => {
  console.error(e);
  process.exitCode = 1;
});
