// zim_isolation_test.mjs - archive pages at an opaque origin (plan 6.4 §4.1), in a real browser
// (Chromium via Playwright). A stand-in server sends /zimview/ pages the headers NomadZimServe.h
// sends (the CSP sandbox page policy, ACAO *, no X-Frame-Options) and serves the card's own
// assets/zim-frame.js. A reader page frames one the way archive.html does and checks:
//   - the archive page can't reach the reader or Nomad's own calls (no same-origin anything)
//   - its storage stand-ins work where the real ones throw
//   - the message protocol: ready {title}, toc, scroll-to, external, open-doc, back
//   - a nested frame's messages never reach the reader
//   - the page can still fetch its own archive (/zimview/, CORS *)
//
//   node tools/pagetest/zim_isolation_test.mjs        (prints SKIP without Playwright)
import { createServer } from 'node:http';
import { readFile } from 'node:fs/promises';
import { createRequire } from 'node:module';
import { dirname, join, normalize } from 'node:path';
import { fileURLToPath } from 'node:url';

const require = createRequire(import.meta.url);
let chromium;
try { ({ chromium } = require('playwright')); } catch (e) {
  console.log('SKIP  zim_isolation_test: Playwright is not installed'); process.exit(0);
}
const tpl = normalize(join(dirname(fileURLToPath(import.meta.url)), '..', '..', 'SD_Card_Template'));
const frameJs = await readFile(join(tpl, 'assets/zim-frame.js'));

const policy = (h) => 'sandbox allow-scripts allow-forms allow-popups allow-modals allow-downloads; ' +
  `default-src http://${h}/zimview/ http://${h}/assets/zim-frame.js data: blob: 'unsafe-inline' 'unsafe-eval'; ` +
  `form-action http://${h}/zimview/; base-uri http://${h}/zimview/`;
const TAG = '<script src="/assets/zim-frame.js"></script>';
const ARTICLE = `<!DOCTYPE html><html><head>${TAG}<title>Moby Dick</title></head><body>
<h1>Chapter 1</h1><p id="t">Call me Ishmael.</p><h2>Loomings</h2>
<a id="out" href="https://example.org/">live web</a>
<a id="doc" href="/zimview/0/A/book.pdf">a PDF</a>
<a id="next" href="/zimview/0/A/two">next</a>
<iframe id="nested" src="/zimview/0/A/nested"></iframe>
<script>
  window.__r = {};
  try { localStorage.setItem('k', 'v'); window.__r.storage = localStorage.getItem('k'); } catch (e) { window.__r.storage = 'threw ' + e.name; }
  try { document.cookie = 'a=1'; window.__r.cookie = document.cookie; } catch (e) { window.__r.cookie = 'threw'; }
  try { window.__r.parentDoc = !!window.parent.document.body; } catch (e) { window.__r.parentDoc = 'blocked'; }
  fetch('/api/secret').then(r => r.text()).then(t => { window.__r.api = t; }, () => { window.__r.api = 'blocked'; });
  fetch('/zimview/0/A/data.json').then(r => r.text()).then(t => { window.__r.own = t; }, () => { window.__r.own = 'blocked'; });
</script></body></html>`;
const NESTED = `<!DOCTYPE html><html><head>${TAG}<title>NESTED</title></head><body><p>inner</p></body></html>`;
const READER = `<!DOCTYPE html><html><body>
<iframe id="article-frame" style="width:600px;height:600px"></iframe>
<script>
  window.__msgs = [];
  window.addEventListener('message', (e) => {
    const f = document.getElementById('article-frame');
    if (e.source !== f.contentWindow) { window.__msgs.push({ stray: true, data: e.data }); return; }
    window.__msgs.push({ origin: e.origin, data: e.data });
  });
  const f = document.getElementById('article-frame');
  f.setAttribute('sandbox', 'allow-scripts allow-forms allow-popups allow-modals allow-downloads');
  f.src = '/zimview/0/A/one';
  window.say = (m) => { m.nomadZim = 1; f.contentWindow.postMessage(m, '*'); };
</script></body></html>`;

const server = createServer((req, res) => {
  const url = new URL(req.url, 'http://x');
  const host = req.headers.host;
  if (url.pathname === '/reader') { res.writeHead(200, { 'content-type': 'text/html' }); return res.end(READER); }
  if (url.pathname === '/assets/zim-frame.js') { res.writeHead(200, { 'content-type': 'text/javascript' }); return res.end(frameJs); }
  if (url.pathname === '/api/secret') { res.writeHead(200, { 'content-type': 'text/plain' }); return res.end('SECRET'); }
  if (url.pathname.startsWith('/zimview/')) {
    const page = { '/zimview/0/A/one': ARTICLE, '/zimview/0/A/two': ARTICLE.replace('Moby Dick', 'Page Two'), '/zimview/0/A/nested': NESTED }[url.pathname];
    const h = { 'access-control-allow-origin': '*', 'cache-control': 'no-store' };
    if (page) { res.writeHead(200, Object.assign(h, { 'content-type': 'text/html', 'content-security-policy': policy(host) })); return res.end(page); }
    if (url.pathname.endsWith('.json')) { res.writeHead(200, Object.assign(h, { 'content-type': 'application/json', 'content-security-policy': 'sandbox' })); return res.end('{"own":1}'); }
    res.writeHead(404, h); return res.end();
  }
  res.writeHead(404); res.end();
});
await new Promise((r) => server.listen(0, '127.0.0.1', r));
const base = `http://127.0.0.1:${server.address().port}`;
let pass = 0, fail = 0;
const check = (ok, what) => { if (ok) pass++; else { fail++; console.log('FAIL  ' + what); } };
const browser = await chromium.launch();
const page = await browser.newPage();
await page.goto(base + '/reader');
const msgs = () => page.evaluate(() => window.__msgs);
await page.waitForFunction(() => window.__msgs.some((m) => m.data && m.data.type === 'ready'), null, { timeout: 10000 }).catch(() => {});
let m = await msgs();
const ready = m.find((x) => x.data && x.data.type === 'ready');
check(!!ready && ready.data.title === 'Moby Dick', 'ready {title} arrives');
check(!!ready && ready.origin === 'null', 'from an opaque origin');
check(!m.some((x) => x.stray || (x.data && x.data.title === 'NESTED')), "a nested frame's messages never reach the reader");
check(await page.evaluate(() => { try { return !document.getElementById('article-frame').contentDocument; } catch (e) { return true; } }), 'the reader cannot look into the page');

const frame = page.frames().find((f) => f.url().endsWith('/zimview/0/A/one'));
await frame.waitForFunction(() => window.__r && window.__r.api && window.__r.own, null, { timeout: 5000 }).catch(() => {});
const r = await frame.evaluate(() => window.__r);
check(r.storage === 'v', `localStorage works in the page (stand-in): ${r.storage}`);
check(r.cookie === 'a=1', `document.cookie works in the page (stand-in): ${r.cookie}`);
check(r.parentDoc === 'blocked', 'the page cannot reach the reader');
check(r.api === 'blocked', 'the page cannot read Nomad\'s own calls');
check(r.own === '{"own":1}', 'the page can still fetch its own archive');

await page.evaluate(() => { window.__msgs.length = 0; window.say({ type: 'toc' }); });
await page.waitForFunction(() => window.__msgs.some((m) => m.data && m.data.type === 'toc'), null, { timeout: 5000 }).catch(() => {});
m = await msgs();
const toc = m.find((x) => x.data && x.data.type === 'toc');
check(!!toc && toc.data.items.length === 2 && toc.data.items[1].text === 'Loomings' && toc.data.items[1].level === 2, 'toc lists the headings');

await page.evaluate(() => { window.__msgs.length = 0; });
await frame.click('#out');
await page.waitForTimeout(300);
m = await msgs();
check(m.some((x) => x.data && x.data.type === 'external'), 'a live-web link says external, and goes nowhere');
check(frame.url().endsWith('/zimview/0/A/one'), 'the page stays put');
await frame.click('#doc');
await page.waitForTimeout(300);
m = await msgs();
const od = m.find((x) => x.data && x.data.type === 'open-doc');
check(!!od && od.data.path === '/zimview/0/A/book.pdf', 'a PDF link asks the reader to open it');

await frame.click('#next');
await page.waitForFunction(() => window.__msgs.some((m) => m.data && m.data.title === 'Page Two'), null, { timeout: 5000 }).catch(() => {});
check((await msgs()).some((x) => x.data && x.data.title === 'Page Two'), 'a link inside the archive loads and says ready');
await page.evaluate(() => { window.__msgs.length = 0; window.say({ type: 'back' }); });
await page.waitForFunction(() => window.__msgs.some((m) => m.data && m.data.title === 'Moby Dick'), null, { timeout: 5000 }).catch(() => {});
check((await msgs()).some((x) => x.data && x.data.title === 'Moby Dick'), 'back goes back');

await browser.close();
server.close();
console.log(`${pass} passed, ${fail} failed`);
process.exit(fail ? 1 : 0);
