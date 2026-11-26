// reader_csp_test.mjs - the PDF and EPUB readers still work under their own strict CSP (plan
// 6.3 §4.3), in Chromium, with the card template's sample books. A stand-in serves the template
// and answers /media?file= with ranges, as the firmware does. Checks the page draws (PDF pages
// on canvases, the EPUB's first chapter in its frame), that no script of Nomad's own is refused,
// and that the policy really is in force (an inline script added later doesn't run).
//
//   node tools/pagetest/reader_csp_test.mjs        (prints SKIP without Playwright)
import { createServer } from 'node:http';
import { readFile, stat } from 'node:fs/promises';
import { createRequire } from 'node:module';
import { dirname, extname, join, normalize } from 'node:path';
import { fileURLToPath } from 'node:url';

const require = createRequire(import.meta.url);
let chromium;
try { ({ chromium } = require('playwright')); } catch (e) {
  console.log('SKIP  reader_csp_test: Playwright is not installed'); process.exit(0);
}
const tpl = normalize(join(dirname(fileURLToPath(import.meta.url)), '..', '..', 'SD_Card_Template'));
const TYPES = { '.html': 'text/html', '.js': 'text/javascript', '.mjs': 'text/javascript', '.css': 'text/css', '.json': 'application/json',
                '.svg': 'image/svg+xml', '.png': 'image/png', '.jpg': 'image/jpeg', '.pdf': 'application/pdf', '.epub': 'application/epub+zip' };

const server = createServer(async (req, res) => {
  const url = new URL(req.url, 'http://x');
  let rel = decodeURIComponent(url.pathname);
  if (url.pathname === '/media') rel = url.searchParams.get('file') || '';
  if (url.pathname.startsWith('/api/') || url.pathname.startsWith('/auth/')) { res.writeHead(404); return res.end(); }
  const file = normalize(join(tpl, rel));
  if (!file.startsWith(tpl)) { res.writeHead(403); return res.end(); }
  try {
    const st = await stat(file);
    const data = await readFile(file);
    const type = TYPES[extname(file).toLowerCase()] || 'application/octet-stream';
    const m = /bytes=(\d*)-(\d*)/.exec(req.headers.range || '');
    if (m) {
      const start = m[1] === '' ? Math.max(0, st.size - +m[2]) : +m[1];
      const end = m[2] === '' || m[1] === '' ? st.size - 1 : Math.min(+m[2], st.size - 1);
      res.writeHead(206, { 'content-type': type, 'content-range': `bytes ${start}-${end}/${st.size}`, 'accept-ranges': 'bytes', 'content-length': end - start + 1 });
      return res.end(data.subarray(start, end + 1));
    }
    res.writeHead(200, { 'content-type': type, 'accept-ranges': 'bytes' });
    res.end(data);
  } catch (e) { res.writeHead(404); res.end(); }
});
await new Promise((r) => server.listen(0, '127.0.0.1', r));
const base = `http://127.0.0.1:${server.address().port}`;
let pass = 0, fail = 0;
const check = (ok, what) => { if (ok) pass++; else { fail++; console.log('FAIL  ' + what); } };
const browser = await chromium.launch();

async function open(path) {
  const page = await browser.newPage();
  const refused = [];
  page.on('console', (m) => { const t = m.text(); if (/Content Security Policy|Refused to/i.test(t)) refused.push(t); });
  page.on('pageerror', (e) => refused.push('pageerror: ' + e.message));
  await page.goto(base + path);
  return { page, refused };
}
// pdf.js asks once whether eval works (FeatureTest), and CSP says no: that one is expected
const ours = (list) => list.filter((t) => !/unsafe-eval/.test(t) || /nomad/i.test(t));

{
  const { page, refused } = await open('/pdf.html?path=' + encodeURIComponent('/Books/TheIliad.pdf'));
  await page.waitForFunction(() => document.querySelectorAll('canvas').length > 0, null, { timeout: 20000 }).catch(() => {});
  check(await page.evaluate(() => document.querySelectorAll('canvas').length > 0), 'pdf.html draws pages under its CSP');
  check(await page.evaluate(() => /\d/.test(document.getElementById('pageTotal').textContent)), 'pdf.html knows the page count');
  const bad = ours(refused);
  check(bad.length === 0, 'pdf.html: nothing of Nomad\'s refused: ' + bad.join(' | '));
  check(await page.evaluate(() => { window.__x = 0; const s = document.createElement('script'); s.textContent = 'window.__x = 1'; document.body.appendChild(s); return window.__x === 0; }),
        'pdf.html: an inline script added later does not run');
  // (no eval: checked statically by check_pages.py; Playwright's evaluate isn't bound by the page's CSP)
  await page.close();
}
{
  const { page, refused } = await open('/epub.html?path=' + encodeURIComponent('/Books/MobyDick.epub'));
  // the first page is the cover: a picture, or text further in
  const shown = () => { const f = document.querySelector('iframe'); try { const b = f.contentDocument.body;
    return !!(b.querySelector('img,svg,image') || b.textContent.trim().length > 50); } catch (e) { return false; } };
  await page.waitForFunction(shown, null, { timeout: 20000 }).catch(() => {});
  check(await page.evaluate(shown), 'epub.html shows the book under its CSP');
  const bad = ours(refused);
  check(bad.length === 0, 'epub.html: nothing of Nomad\'s refused: ' + bad.join(' | '));
  check(await page.evaluate(() => { window.__x = 0; const s = document.createElement('script'); s.textContent = 'window.__x = 1'; document.body.appendChild(s); return window.__x === 0; }),
        'epub.html: an inline script added later does not run');
  await page.close();
}
await browser.close();
server.close();
console.log(`${pass} passed, ${fail} failed`);
process.exit(fail ? 1 : 0);
