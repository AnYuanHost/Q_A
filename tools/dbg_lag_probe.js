const path = 'C:/Users/AnYuanHost/AppData/Local/npm-cache/_npx/9833c18b2d85bc59/node_modules/playwright-core';
const { chromium } = require(path);
const fs = require('fs');
const ROOT = 'D:/AGI/Q_A/AI0001/Q_A';
const LAN = fs.readFileSync(ROOT + '/KRS/Data/KRS_Solution/cases/MathCase_UIntAdd.lan', 'utf8');
const PI = fs.readFileSync(ROOT + '/KRS/Data/KRS_Solution/cases/MathCase_UIntAdd.pi', 'utf8');
const sleep = (ms) => new Promise(r => setTimeout(r, ms));

(async () => {
  const browser = await chromium.launch({ headless: true, executablePath: 'C:/Users/AnYuanHost/AppData/Local/ms-playwright/chromium_headless_shell-1217/chrome-headless-shell-win64/chrome-headless-shell.exe' });
  const page = await browser.newPage();
  page.on('pageerror', (e) => console.log('[PAGE-EXC]', String(e).slice(0, 200)));

  await page.addInitScript(() => {
    window.__probe = { ops: [], frames: [] };
    let last = performance.now();
    const tick = () => { const now = performance.now(); const d = now - last; if (d > 120) window.__probe.frames.push({ d: Math.round(d), t: Math.round(now) }); last = now; requestAnimationFrame(tick); };
    requestAnimationFrame(tick);
    const arm = setInterval(() => {
      if (window.QAPluginHost && window.QAPluginHost.call && !window.QAPluginHost.__probed) {
        const orig = window.QAPluginHost.call.bind(window.QAPluginHost);
        window.QAPluginHost.__probed = true;
        window.QAPluginHost.call = async (plugin, cmd, args) => {
          const t0 = performance.now();
          try { return await orig(plugin, cmd, args); }
          finally { window.__probe.ops.push({ p: plugin, c: cmd, ms: Math.round(performance.now() - t0), t: Math.round(t0) }); }
        };
        clearInterval(arm);
      }
    }, 20);
  });

  await page.goto('http://localhost:3789', { waitUntil: 'domcontentloaded' });
  await sleep(4000);
  await page.click('.nav-item[data-view="workspace"]'); await sleep(1000);
  await page.click('#ide-tabs [data-tab="script"]'); await sleep(400);
  await page.fill('#ws-lan', LAN); await page.fill('#ws-pi', PI);

  const resetProbe = () => page.evaluate(() => { window.__probe.ops = []; window.__probe.frames = []; });
  const waitLoad = async (ms) => {
    await page.waitForFunction((n) => window.__probe.ops.filter(o => o.c === 'loadTask').length > 0, null, { timeout: ms || 120000, polling: 50 }).catch(() => {});
    await sleep(600);
  };
  const dump = async (label, t0) => {
    const total = Date.now() - t0;
    const ops = await page.evaluate(() => window.__probe.ops.slice());
    const frames = await page.evaluate(() => window.__probe.frames.slice());
    const stat = await page.$eval('#dbg-stat', el => el.textContent).catch(() => 'DEAD');
    const vstat = await page.$eval('#dbg-vars-stat', el => el.textContent).catch(() => '?');
    console.log(`\n=== ${label}: ${total}ms | stat="${stat}" | vars="${vstat}" ===`);
    ops.forEach(o => console.log(`  ${o.p}.${o.c}  ${o.ms}ms  @${o.t}`));
    console.log('  卡顿帧(>120ms):', JSON.stringify(frames));
  };

  // 1) 首次进入调试
  await resetProbe();
  let t0 = Date.now();
  await page.click('#ws-view-debug');
  await waitLoad();
  await dump('进入调试（首次载入）', t0);

  // 2) 重置 ×3
  for (let k = 0; k < 3; k++) {
    await resetProbe();
    t0 = Date.now();
    await page.click('#dbg-reset');
    await waitLoad();
    await dump(`重置 #${k + 1}`, t0);
  }

  // 3) 单步耗时
  await resetProbe();
  t0 = Date.now();
  await page.click('#dbg-next');
  await page.waitForFunction(() => window.__probe.ops.filter(o => o.c === 'step').length > 0, null, { timeout: 60000, polling: 20 }).catch(() => {});
  await sleep(300);
  await dump('单次「下一步」', t0);

  await browser.close();
  console.log('\nPROBE DONE');
})().catch(e => { console.log('FATAL', String(e).slice(0, 400)); process.exit(1); });
