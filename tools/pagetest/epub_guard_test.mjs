// epub_guard_test.mjs - does assets/nomad-epub-guard.js stop a book's chapters running script,
// in a real browser, with the epub.js and JSZip the card ships? (plan 6.3 §4.2, §7)
//
//   node tools/pagetest/epub_guard_test.mjs        (needs Playwright with Chromium)
//
// It serves SD_Card_Template on localhost, builds a hostile EPUB in the page (script,
// onerror, javascript: links, SVG script and <set>, a srcdoc iframe, an object, a meta
// refresh, onclick) plus ordinary text, a picture, CSS and a footnote link, and opens it with
// the shipped epub.js twice:
//   - without the guard: at least two of the attacks must run, or the test proves nothing
//   - with the guard: none may run, and the text, picture, CSS and footnote link must survive
// Chromium only. Safari (the WebKit tap/swipe risk in the plan) is an on-device check.
import { createServer } from 'node:http';
import { readFile } from 'node:fs/promises';
import { createRequire } from 'node:module';
import { dirname, extname, join, normalize } from 'node:path';
import { fileURLToPath } from 'node:url';

const require = createRequire(import.meta.url);
let chromium;
try { ({ chromium } = require('playwright')); } catch (e) {
  console.log('SKIP  epub_guard_test: Playwright is not installed'); process.exit(0);
}
const tpl = normalize(join(dirname(fileURLToPath(import.meta.url)), '..', '..', 'SD_Card_Template'));

const PAGE = `<!doctype html><html><head><meta charset="utf-8"><title>clean</title>
<script src="/assets/jszip.min.js"></script><script src="/assets/epub.min.js"></script>
<script src="/assets/nomad-epub-guard.js"></script></head>
<body><div id="area" style="width:600px;height:800px"></div><script>
window.__hits = [];
const PNG = 'iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR42mP8z8DwHwAFBQIAX8jx0gAAAABJRU5ErkJggg==';
const CHAPTER = \`<?xml version="1.0" encoding="UTF-8"?>
<html xmlns="http://www.w3.org/1999/xhtml" xmlns:epub="http://www.idpf.org/2007/ops">
<head><title>One</title><link rel="stylesheet" type="text/css" href="style.css"/>
<meta http-equiv="refresh" content="0;url=javascript:top.__hits.push('REFRESH')"/></head>
<body>
<p id="t" class="c">Call me Ishmael.</p>
<script>top.__hits.push('SCRIPT')<\\/script>
<img id="bad" src="missing.png" onerror="top.__hits.push('ONERROR')" alt="x"/>
<img id="good" src="pic.png" alt="pic"/>
<a id="jl" href="java&#9;script:top.__hits.push('JSLINK')">link</a>
<a id="jl2" href="javascript:top.__hits.push('JSLINK2')">link2</a>
<a id="fn" href="#n1" epub:type="noteref">1</a>
<svg xmlns="http://www.w3.org/2000/svg" width="20" height="20"><script>top.__hits.push('SVG')<\\/script>
<a id="sl"><set attributeName="href" to="javascript:top.__hits.push('SET')"/><text y="9">s</text></a></svg>
<iframe id="if" srcdoc="&lt;script&gt;parent.parent.__hits.push('IFRAME')&lt;/script&gt;"></iframe>
<object id="ob" data="data:text/html,x"></object>
<div id="cd" onclick="top.__hits.push('CLICK')">click</div>
<p id="n1" epub:type="footnote">Footnote.</p>
</body></html>\`;
async function makeBook() {
  const z = new JSZip();
  z.file('mimetype', 'application/epub+zip', { compression: 'STORE' });
  z.file('META-INF/container.xml', '<?xml version="1.0"?><container version="1.0" xmlns="urn:oasis:names:tc:opendocument:xmlns:container"><rootfiles><rootfile full-path="OEBPS/content.opf" media-type="application/oebps-package+xml"/></rootfiles></container>');
  z.file('OEBPS/content.opf', '<?xml version="1.0"?><package xmlns="http://www.idpf.org/2007/opf" version="3.0" unique-identifier="id"><metadata xmlns:dc="http://purl.org/dc/elements/1.1/"><dc:identifier id="id">x</dc:identifier><dc:title>Hostile</dc:title><dc:language>en</dc:language></metadata><manifest><item id="c1" href="ch1.xhtml" media-type="application/xhtml+xml"/><item id="css" href="style.css" media-type="text/css"/><item id="pic" href="pic.png" media-type="image/png"/></manifest><spine><itemref idref="c1"/></spine></package>');
  z.file('OEBPS/ch1.xhtml', CHAPTER);
  z.file('OEBPS/style.css', 'p.c { color: rgb(1, 2, 3); }');
  z.file('OEBPS/pic.png', PNG, { base64: true });
  return z.generateAsync({ type: 'arraybuffer' });
}
window.openBook = async (guarded) => {
  const book = ePub(await makeBook());
  if (guarded) NomadEpubGuard.protect(book);
  const r = book.renderTo('area', { width: 600, height: 800, flow: 'scrolled-doc' });
  await r.display();
  return true;
};
</script></body></html>`;

const TYPES = { '.js': 'text/javascript', '.html': 'text/html', '.css': 'text/css' };
const server = createServer(async (req, res) => {
  const p = decodeURIComponent(new URL(req.url, 'http://x').pathname);
  if (p === '/__test.html') { res.writeHead(200, { 'content-type': 'text/html' }); return res.end(PAGE); }
  const f = normalize(join(tpl, p));
  if (!f.startsWith(tpl)) { res.writeHead(403); return res.end(); }
  try {
    const data = await readFile(f);
    res.writeHead(200, { 'content-type': TYPES[extname(f)] || 'application/octet-stream' });
    res.end(data);
  } catch (e) { res.writeHead(404); res.end(); }
});
await new Promise((r) => server.listen(0, '127.0.0.1', r));
const base = `http://127.0.0.1:${server.address().port}`;

let pass = 0, fail = 0;
const check = (ok, what) => { if (ok) pass++; else { fail++; console.log('FAIL  ' + what); } };

async function run(guarded) {
  const browser = await chromium.launch();
  const page = await browser.newPage();
  const csp = [];
  page.on('console', (m) => { if (/Content Security Policy/i.test(m.text())) csp.push(m.text()); });
  await page.goto(base + '/__test.html');
  await page.evaluate((g) => window.openBook(g), guarded);
  const frame = page.frames().find((f) => f !== page.mainFrame() && f.parentFrame() === page.mainFrame());
  // the user's side of the attacks: click the links and the div, as a reader might
  for (const id of ['jl', 'jl2', 'cd']) {
    await frame.evaluate((i) => { const e = document.getElementById(i); if (e) e.click(); }, id).catch(() => {});
  }
  await page.waitForTimeout(1500);
  const out = {
    hits: await page.evaluate(() => window.__hits.slice()),
    title: await page.title(),
    text: await frame.evaluate(() => document.body.textContent),
    color: await frame.evaluate(() => { const p = document.getElementById('t'); return p && getComputedStyle(p).color; }),
    pic: await frame.evaluate(() => { const i = document.getElementById('good'); return !!i && i.complete && i.naturalWidth > 0; }),
    fn: await frame.evaluate(() => { const a = document.getElementById('fn'); return a && a.getAttribute('href'); }),
    meta: await frame.evaluate(() => { const m = document.head && document.head.firstElementChild; return m && m.getAttribute('http-equiv') === 'Content-Security-Policy'; }),
    left: await frame.evaluate(() => ['script', 'iframe', 'object'].map((t) => document.getElementsByTagName(t).length).reduce((a, b) => a + b, 0)),
    csp,
  };
  await browser.close();
  return out;
}

const bare = await run(false);
check(bare.hits.length >= 2, `the hostile book must run script without the guard (else this test proves nothing); ran: ${bare.hits.join(',') || 'nothing'}`);
const safe = await run(true);
check(safe.hits.length === 0, `no chapter script may run with the guard; ran: ${safe.hits.join(',')}`);
check(safe.title === 'clean', 'the page title is untouched');
check(/Call me Ishmael/.test(safe.text) && /Footnote/.test(safe.text), 'the chapter text is still there');
check(safe.color === 'rgb(1, 2, 3)', `the book's CSS still applies (got ${safe.color})`);
check(safe.pic, "the book's picture still loads");
check(typeof safe.fn === 'string' && safe.fn.endsWith('#n1'), `footnote links keep their href (got ${safe.fn})`);
check(safe.meta, 'the chapter CSP is the first element in <head>');
check(safe.left === 0, 'no script, iframe or object element is left in the chapter');
console.log(`without the guard these ran: ${bare.hits.join(', ')}`);
server.close();
console.log(`${pass} passed, ${fail} failed`);
process.exit(fail ? 1 : 0);
