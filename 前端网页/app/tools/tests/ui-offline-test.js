async page => {
  // 离线模式：用纯静态服务（无 /api）复现"后端不可达 → 降级快照"（5 视图架构）
  // 前置：node app/tools/serve-static.js 3790
  await page.goto('http://localhost:3790/');
  await page.waitForTimeout(3500);
  await page.screenshot({ path: 'verify-offline-overview.png' });
  const mode = await page.evaluate(() => (typeof DataSource !== 'undefined' ? DataSource.mode : 'DataSource未加载'));
  const pill = await page.textContent('#mode-pill');
  const link = await page.textContent('#link-mode');

  // 02 知识库 + 单元表 + 依赖视图
  await page.click("button[data-view='kbase']");
  await page.waitForTimeout(1200);
  const kbCount = await page.evaluate(() => document.querySelectorAll('#kb-list [data-kb]').length);
  await page.click("button[data-kmode='table']");
  await page.waitForTimeout(400);
  const kbRows = await page.evaluate(() => document.querySelectorAll('#kb-table tbody tr').length);
  await page.click('#kb-depview');
  await page.waitForTimeout(600);
  const depNodes = await page.evaluate(() => document.querySelectorAll('#kb-depview-body svg g[data-kb-node]').length);

  // 03 解决方案 + 单方案流图
  await page.click("button[data-view='solutions']");
  await page.waitForTimeout(1200);
  const solCount = await page.evaluate(() => document.querySelectorAll('#sol-list [data-si]').length);

  // 04 内核快照
  await page.click("button[data-view='cases']");
  await page.waitForTimeout(1000);
  await page.screenshot({ path: 'verify-offline-cases.png' });
  const icCards = await page.evaluate(() => document.querySelectorAll('#ic-overview .ic-card').length);

  return JSON.stringify({ dataSourceMode: mode, modePill: pill, linkBadge: link, kbCount, kbRows, depNodes, solCount, icCards });
}
