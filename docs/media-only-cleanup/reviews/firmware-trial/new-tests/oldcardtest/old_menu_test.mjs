// old_menu_test.mjs - the v1.0.1 home page (menu.html as every field card holds it) against the
// 2.0.0 firmware's answers, in Chromium: whatever the saved config says and whatever tiles the
// phone remembers, it must show Movies, Shows, Music and Gallery and nothing else.
//   node old_menu_test.mjs TEMPLATE_DIR UICFG_BIN MENU_JSON
import { createServer } from 'node:http';
import { readFile } from 'node:fs/promises';
import { execFileSync } from 'node:child_process';
import { extname, join, normalize } from 'node:path';
import { createRequire } from 'node:module';
const require = createRequire(join(process.cwd(), 'x.js'));
let chromium;
try { chromium = require('playwright').chromium; } catch (e) { console.log('FAIL  playwright not found (set NODE_PATH)'); process.exit(1); }
const [tpl, uicfgBin, menuJsonPath] = process.argv.slice(2);
const menuJson = await readFile(menuJsonPath, 'utf8');
const TYPES = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css', '.json': 'application/json', '.svg': 'image/svg+xml', '.png': 'image/png' };
let saved = '{}', firmware = 'new';     // 'new': 2.0.0's answers. 'naive': no shims (the control)
const server = createServer(async (req, res) => {
  const url = new URL(req.url, 'http://x');
  const json = (code, s) => { res.writeHead(code, { 'content-type': 'application/json', 'cache-control': 'no-store' }); res.end(s); };
  if (url.pathname === '/api/ui-config') return json(200, firmware === 'new' ? execFileSync(uicfgBin, { input: saved }).toString() : saved);
  if (url.pathname === '/api/menu') return firmware === 'new' ? json(200, menuJson) : json(404, '{"error":"not found"}');
  if (url.pathname.startsWith('/api/')) return json(404, '{"error":"not found"}');
  if (url.pathname === '/listfiles') {                     // an old card: the sample folders are there
    const dir = url.searchParams.get('dir') || '/';
    return json(200, JSON.stringify([{ name: 'readme.txt', isDirectory: false, size: 1, path: dir + '/readme.txt' }]));
  }
  let p = url.pathname === '/' || url.pathname === '/menu' ? '/menu.html' : url.pathname;
  const file = normalize(join(tpl, decodeURIComponent(p)));
  if (!file.startsWith(tpl)) { res.writeHead(403); return res.end(); }
  try { const d = await readFile(file); res.writeHead(200, { 'content-type': TYPES[extname(file)] || 'application/octet-stream' }); res.end(d); }
  catch (e) { res.writeHead(404); res.end(); }
});
await new Promise((r) => server.listen(0, '127.0.0.1', r));
const base = `http://127.0.0.1:${server.address().port}`;
let pass = 0, fail = 0;
const check = (ok, what) => { if (ok) pass++; else { fail++; console.log('FAIL  ' + what); } };
const browser = await chromium.launch();
const ALL = { archive: true, games: true, maps: true, translate: true, cookbook: true, workshop: true };
async function tiles(cfg, mode, remembered) {
  saved = cfg; firmware = mode;
  const ctx = await browser.newContext();
  const page = await ctx.newPage();
  await page.addInitScript((st) => { if (st) localStorage.setItem('nomadMenuTiles.v1', JSON.stringify(st)); }, remembered);
  await page.goto(base + '/menu', { waitUntil: 'load' });
  await page.waitForTimeout(1500);
  const shown = await page.evaluate(() => [...document.querySelectorAll('.tile[data-bucket]')]
    .filter((t) => t.style.display !== 'none').map((t) => t.dataset.bucket).sort());
  await ctx.close();
  return shown.join(',');
}
const FOUR = 'Gallery,Movies,Music,Shows';
const tplCfg = await readFile(join(tpl, '.system-ui.json'), 'utf8');
for (const [name, cfg] of [['the template default (7 hidden)', tplCfg], ['nothing hidden (a 2.0.0 admin saved)', '{"v":2,"hiddenPages":[]}'],
                           ['an old admin un-hid Books and Chat', '{"v":2,"hiddenPages":["games","maps"]}'], ['no file at all', '{}'],
                           ['unreadable', 'not json']]) {
  for (const remembered of [null, ALL]) {
    const got = await tiles(cfg, 'new', remembered);
    check(got === FOUR, `${name}, ${remembered ? 'phone remembers every tile' : 'fresh phone'}: shows ${got}`);
  }
}
// the control: without the shims the same page shows removed sections (proves the test can fail)
const naive = await tiles('{"v":2,"hiddenPages":[]}', 'naive', ALL);
check(naive !== FOUR && naive.includes('Books'), `control without the shims shows removed tiles (got ${naive})`);
console.log(`old_menu_test: ${pass} passed, ${fail} failed   (control showed: ${naive})`);
await browser.close(); server.close();
process.exit(fail ? 1 : 0);
