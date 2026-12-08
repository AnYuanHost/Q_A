async page => {
  // 前置：start-all.cmd（默认 3789，当前 5 视图架构：工作区 -> 脚本 标签页）
  await page.goto('http://localhost:3789/#workspace');
  await page.waitForTimeout(2000);
  await page.click("button[data-view='workspace']");
  await page.waitForTimeout(600);
  // 切换到工作区「脚本」编辑器标签页
  await page.click("#ide-tabs [data-tab='script']");
  await page.waitForTimeout(500);
  // 填入示例脚本并触发规则校验
  await page.evaluate(() => {
    const lan = document.querySelector('#ws-lan');
    const pi = document.querySelector('#ws-pi');
    if (lan && !lan.value.trim() && window.LanToolkit) lan.value = LanToolkit.SAMPLE_LAN;
    if (pi && !pi.value.trim() && window.LanToolkit) pi.value = LanToolkit.SAMPLE_PI;
    if (lan) lan.dispatchEvent(new Event('input'));
    if (pi) pi.dispatchEvent(new Event('input'));
  });
  await page.click('#ws-btn-validate');
  await page.waitForTimeout(500);
  const issueCount = await page.textContent('#ws-issue-count');
  const issueItems = await page.evaluate(() => document.querySelectorAll('#ws-issues .issue-item').length);
  await page.screenshot({ path: 'verify-workbench.png', fullPage: false });
  // 编辑参数表制造缺失参数错误再校验
  await page.evaluate(() => {
    const pi = document.querySelector('#ws-pi');
    pi.value = 'EmptyElement  EmptyElement  EmptyElement  Unlimited  Common\nUIntA String UIntA Unlimited Login';
    pi.dispatchEvent(new Event('input'));
  });
  await page.click('#ws-btn-validate');
  await page.waitForTimeout(500);
  const issueCount2 = await page.textContent('#ws-issue-count');
  return JSON.stringify({ issueCount, issueItems, issueCount2 });
}
