const {chromium, expect} = require('@playwright/test');
(async () => {
  const browser = await chromium.connectOverCDP('http://127.0.0.1:' + process.argv[2]);
  try {
    const page = browser.contexts()[0].pages().find(p => p.url() === 'https://preview.invalid/index.html');
    if (!page) throw Error('Missing preview');
    await expect(page.getByRole('heading',{ name:'Features at a glance' })).toBeVisible();
    await expect(page.locator('[data-rendered=true] .drawing svg')).toContainText('Active editor');
    console.log('Markdown and embedded Mermaid rendered in Notepad++');
    await page.getByRole('button', {name:'More preview options'}).click();
    const toggle = page.getByRole('switch', {name:'Animate diagrams'});
    const initial = await toggle.getAttribute('aria-checked');
    try {
      if (initial === 'false') await toggle.click();
      const edge = page.locator('[data-flow-direction="forward"] + .flow-stripes polyline').first();
      await expect(edge).toHaveCSS('animation-name','merkdown-flow');
      const offset = await edge.evaluate(e => getComputedStyle(e).strokeDashoffset);
      await expect.poll(() => edge.evaluate(e => getComputedStyle(e).strokeDashoffset)).not.toBe(offset);
      await page.keyboard.press('Escape');
      await page.getByRole('link',{name:'Raw diagram'}).click();
      await expect(page.locator('[data-rendered=true] .drawing svg')).toContainText('Destination');
      await expect(edge).toHaveCSS('animation-name','merkdown-flow');
      console.log('Directional CSS motion passed on embedded and raw diagrams');
    } finally {
      if (initial === 'false') {
        if (!await toggle.isVisible()) await page.getByRole('button', {name:'More preview options'}).click();
        if (await toggle.getAttribute('aria-checked') === 'true') await toggle.click();
      }
    }
    await expect(page.locator('[data-rendered=true] .drawing svg')).toContainText('Destination');
    console.log('Relative link, tab change and raw Mermaid passed');
  } finally { await browser.close(); }
})().catch(e=>{console.error(e.message);process.exit(1)});
