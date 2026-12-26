// Baut die zweiseitige Kurzanleitung: docs/Anleitung-A4.pdf und docs/Anleitung-A4-EN.pdf aus docs/anleitung-a4/
//
//   node tools/make_anleitung.js        braucht Playwright mit Chromium
const { chromium } = require('playwright');
const path = require('path');
const docs = path.join(__dirname, '..', 'docs');

(async () => {
  const browser = await chromium.launch();
  for (const [src, out] of [['anleitung.html', 'Anleitung-A4.pdf'], ['anleitung-en.html', 'Anleitung-A4-EN.pdf']]) {
    const page = await browser.newPage();
    await page.goto('file://' + path.join(docs, 'anleitung-a4', src));
    const problems = await page.evaluate(async () => {
      await document.fonts.ready;
      return [...document.images].filter(i => !i.naturalWidth).map(i => 'Bild fehlt: ' + i.getAttribute('src'))
        .concat([...document.querySelectorAll('.page')].filter(p => p.scrollHeight > p.clientHeight + 1).map(() => 'Seite läuft über'));
    });
    if (problems.length) { console.error(src + ': ' + problems.join(', ')); process.exitCode = 1; continue; }
    await page.pdf({ path: path.join(docs, out), format: 'A4', printBackground: true, preferCSSPageSize: true });
    console.log('docs/' + out);
  }
  await browser.close();
})();
