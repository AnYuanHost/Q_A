async page => {
  // 前置：start-all.cmd（默认 3789，当前 5 视图架构：04 内核快照 & /api/v1/issues 台账契约）
  await page.goto('http://localhost:3789/');
  await page.waitForTimeout(2000);
  await page.click("button[data-view='cases']");
  await page.waitForTimeout(1200);
  const icCards = await page.evaluate(() => document.querySelectorAll('#ic-overview .ic-card').length);
  const ledger = await page.evaluate(async () => {
    const r = await fetch('/api/v1/issues');
    const j = await r.json();
    return j && j.data ? { total: j.data.total, open: j.data.open } : null;
  });
  await page.screenshot({ path: 'verify-inspect-and-issues.png' });
  return JSON.stringify({ icCards, ledger });
}
