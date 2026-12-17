const { test, expect } = require('@playwright/test');
const path = require('node:path');
test('packaged WebView2 bridge handles Markdown, unsaved changes and raw Mermaid', async ({page}) => {
  page.on('pageerror', error => console.log(error.message)); page.on('console', msg => console.log(msg.text()));
  await page.route('https://preview.invalid/**', route => route.fulfill({
    path: path.join('dist',path.basename(route.request().url()))
  }));
  await page.addInitScript(() => {
    window.calls = []; window.chrome ??= {};
    window.chrome.webview = {
      postMessage: s => window.calls.push(s),
      addEventListener: (_,cb) => {window.receive = data => cb({data});}
    };
  });
  await page.goto('https://preview.invalid/index.html');
  await expect.poll(() => page.evaluate(() => window.calls)).toContain('ready');
  await page.evaluate(() => window.receive('source\nlight:markdown:1\n# Héllo 世界\n\n[Details](details.md)\n\n|ID|Name|\n|---|---|\n\n|1|Example|'));
  await expect(page.getByRole('heading')).toHaveText('Héllo 世界');
  await expect(page.locator('tbody td').last()).toHaveText('Example');
  await page.getByRole('link',{name:'Details'}).click();
  await expect.poll(() => page.evaluate(() => window.calls)).toContain('file\ndetails.md');
  await page.evaluate(() => window.receive('source\ndark:markdown:1\n# Updated'));
  await expect(page.getByRole('heading')).toHaveText('Updated');
  await page.evaluate(() => window.receive('source\ndark:mermaid:2\nflowchart TD\n A --> B'));
  await expect(page.locator('[data-rendered=true]')).toHaveCount(1);
  await expect(page.locator('body')).toHaveClass('vscode-dark');
});

