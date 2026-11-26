// zim_app_bridge_test.mjs - archive.html's app mode in an opaque frame (plan 6.4 §4.1.5), in
// Chromium. The shim is taken from archive.html as it ships; a stand-in reader answers its
// 'get' messages the way archive.html's listener does. Checks that an app in a
// sandbox="allow-scripts" srcdoc frame can still read its archive through the bridge (fetch,
// XHR, a <script src> it adds), keeps working storage, can't reach the reader, and that a
// file tap goes to the reader as open-file.
//
//   node tools/pagetest/zim_app_bridge_test.mjs        (prints SKIP without Playwright)
import { createServer } from 'node:http';
import { readFileSync } from 'node:fs';
import { createRequire } from 'node:module';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const require = createRequire(import.meta.url);
let chromium;
try { ({ chromium } = require('playwright')); } catch (e) {
  console.log('SKIP  zim_app_bridge_test: Playwright is not installed'); process.exit(0);
}
const html = readFileSync(join(dirname(fileURLToPath(import.meta.url)), '../../SD_Card_Template/archive.html'), 'utf8');
const at = html.indexOf('const shim = `');
const end = html.indexOf('})();<\\/script>`;', at);
if (at < 0 || end < 0) { console.log('FAIL  the app-mode shim was not found in archive.html'); process.exit(1); }
// the template literal's text, with its two interpolations made plain
const shimSrc = html.slice(at + 'const shim = `'.length, end + '})();<\\/script>'.length);

const READER = `<!DOCTYPE html><html><body><iframe id="f" style="width:400px;height:300px"></iframe><script>
const FILES = { 'data.json': '{"answer":42}', 'lib.js': 'window.__lib = "loaded";' };
window.__got = []; window.__opened = [];
const f = document.getElementById('f');
window.addEventListener('message', (e) => {
  if (e.source !== f.contentWindow || e.origin !== 'null') return;
  const d = e.data;
  if (!d || d.nomadZim !== 1 || typeof d.path !== 'string') return;
  if (d.type === 'get') {
    window.__got.push(d.path);
    const t = FILES[d.path];
    if (t == null) { f.contentWindow.postMessage({ nomadZim: 1, type: 'got', id: d.id, err: 'not in this archive' }, '*'); return; }
    const buf = new TextEncoder().encode(t).buffer;
    f.contentWindow.postMessage({ nomadZim: 1, type: 'got', id: d.id, buf, mime: 'application/json' }, '*', [buf]);
  } else if (d.type === 'open-file') window.__opened.push(d.path);
});
const hash = '', location_origin = location.origin;
const shim = SHIM;
const app = '<!DOCTYPE html><html><head></head><body><a id="pdf" href="docs/book.pdf">pdf</a><script>' +
  'window.__r = {};' +
  'try { localStorage.setItem("k","v"); __r.storage = localStorage.getItem("k"); } catch (e) { __r.storage = "threw"; }' +
  'try { __r.parent = !!parent.document.body; } catch (e) { __r.parent = "blocked"; }' +
  'fetch("data.json").then(r => r.json()).then(j => { __r.fetch = j.answer; }, () => { __r.fetch = "failed"; });' +
  'var x = new XMLHttpRequest(); x.open("GET", "./data.json"); x.onload = function(){ __r.xhr = JSON.parse(x.responseText).answer; }; x.send();' +
  'fetch("missing.bin").then(() => { __r.missing = "got"; }, () => { __r.missing = "refused"; });' +
  'var s = document.createElement("script"); s.src = "lib.js"; s.onload = function(){ __r.script = window.__lib; }; document.head.appendChild(s);' +
  '<\\/script></body></html>';
f.setAttribute('sandbox', 'allow-scripts allow-downloads');
f.srcdoc = app.replace('<head>', '<head>' + shim);
</script></body></html>`;

const server = createServer((req, res) => {
  if (req.url === '/reader') {
    // the shim as archive.html builds it: ${JSON.stringify(location.origin)} and the hash line
    const body = READER.replace('SHIM', '`' + shimSrc + '`');
    res.writeHead(200, { 'content-type': 'text/html' }); return res.end(body);
  }
  res.writeHead(404); res.end();
});
await new Promise((r) => server.listen(0, '127.0.0.1', r));
const base = `http://127.0.0.1:${server.address().port}`;
let pass = 0, fail = 0;
const check = (ok, what) => { if (ok) pass++; else { fail++; console.log('FAIL  ' + what); } };
const browser = await chromium.launch();
const page = await browser.newPage();
page.on('pageerror', (e) => console.log('page error:', e.message));
await page.goto(base + '/reader');
await page.waitForTimeout(500);
const frame = page.frames().find((fr) => fr !== page.mainFrame());
await frame.waitForFunction(() => window.__r && __r.fetch !== undefined && __r.xhr !== undefined && __r.script !== undefined && __r.missing !== undefined, null, { timeout: 8000 }).catch(() => {});
const r = await frame.evaluate(() => window.__r);
check(r.fetch === 42, `fetch reads the archive through the bridge (${r.fetch})`);
check(r.xhr === 42, `XHR reads it too (${r.xhr})`);
check(r.script === 'loaded', `a <script src> the app adds runs (${r.script})`);
check(r.missing === 'refused', 'a file not in the archive is refused');
check(r.storage === 'v', `storage works in the opaque frame (${r.storage})`);
check(r.parent === 'blocked', 'the app cannot reach the reader');
await frame.click('#pdf');
await page.waitForTimeout(300);
const opened = await page.evaluate(() => window.__opened);
check(opened.length === 1 && opened[0] === 'docs/book.pdf', 'a file tap asks the reader to open it');
check(await page.evaluate(() => window.__got.indexOf('data.json') >= 0), 'reads arrive at the reader as get messages');
await browser.close();
server.close();
console.log(`${pass} passed, ${fail} failed`);
process.exit(fail ? 1 : 0);
