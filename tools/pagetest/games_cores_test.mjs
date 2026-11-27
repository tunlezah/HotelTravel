// games_cores_test.mjs - the Games page never runs an emulator core from cdn.emulatorjs.org, in
// a real browser (Chromium via Playwright), against a stand-in for Travel: /api/index lists the
// card's /Games plus an N64, a PlayStation and a Master System game, and HEAD /media answers for
// the cores folder. Every request for another host is aborted and counted.
//   - with no N64 or PlayStation core on the card (the template), their games and their entries
//     in the console filter are gone, a note says why, and the page asks nothing of the CDN
//   - a core on the card brings them back, and EJS_core names it (parallel_n64 first on an
//     iPhone, as EmulatorJS orders them); one of its two builds alone isn't enough
//   - Freedoom starts on the card's prboom core under the page's CSP, and a Master System game
//     on genesis_plus_gx (EmulatorJS's own pick for it, smsplus, isn't on the card)
//   - every system the page can start comes, by EmulatorJS's own getCore(), to a core on the
//     template, or to one the page checks for
//   - the CSP: with the prboom core gone from the card, EmulatorJS falls back to the CDN and the
//     browser refuses it before it reaches the network; so is a fetch there from the page
//
// The page is http://travel.test:<port>, not 127.0.0.1: on localhost or 127.0.0.1 EmulatorJS
// asks the CDN for its latest version, and Travel is never either.
//
//   node tools/pagetest/games_cores_test.mjs        (prints SKIP without Playwright)
import { createServer } from 'node:http';
import { existsSync } from 'node:fs';
import { readdir, readFile, stat } from 'node:fs/promises';
import { dirname, extname, join, normalize } from 'node:path';
import { fileURLToPath } from 'node:url';
import { chromiumOrSkip } from './browser.mjs';

const chromium = chromiumOrSkip('games_cores_test');
const tpl = normalize(join(dirname(fileURLToPath(import.meta.url)), '..', '..', 'SD_Card_Template'));
const CORES = '/EmulatorJS/data/cores/';
const TYPES = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css', '.json': 'application/json',
                '.svg': 'image/svg+xml', '.png': 'image/png', '.jpg': 'image/jpeg', '.ico': 'image/x-icon', '.wasm': 'application/wasm' };
const HOST = 'travel.test';

// A Master System cartridge that does nothing: di; jr -2, and the header at 0x7ff0
const SMS = Buffer.alloc(32768);
SMS.set([0xf3, 0x18, 0xfe], 0);
SMS.write('TMR SEGA', 0x7ff0, 'latin1');
SMS[0x7fff] = 0x4c;                       // export SMS, 32 KB
const SMS_PATH = '/Games/Test Card.sms';
const MORE_GAMES = [
  { t: 'f', n: 'Moon Walk.z64', p: '/Games/N64/Moon Walk.z64', sz: 8388608 },   // never fetched
  { t: 'f', n: 'Disc Racer.chd', p: '/Games/PS1/Disc Racer.chd', sz: 300000000 },
  { t: 'f', n: 'Test Card.sms', p: SMS_PATH, sz: SMS.length },
];

let added = new Set(), gone = new Set();    // core files this card has beyond the template's, or lacks
const served = [];                          // every path asked for, with its method
async function body(rel) {
  if (rel === SMS_PATH) return SMS;
  if (rel.startsWith(CORES)) {
    const name = rel.slice(CORES.length);
    if (gone.has(name)) return null;
    if (added.has(name)) return Buffer.from('not a real core: ' + name);
  }
  const file = normalize(join(tpl, rel));
  if (!file.startsWith(tpl + '/')) return null;
  try { return (await stat(file)).isFile() ? await readFile(file) : null; } catch (e) { return null; }
}
const server = createServer(async (req, res) => {
  const url = new URL(req.url, 'http://x');
  const json = (code, o) => { res.writeHead(code, { 'content-type': 'application/json' }); res.end(JSON.stringify(o)); };
  served.push(req.method + ' ' + decodeURIComponent(url.pathname) + (url.pathname === '/media' ? '?' + url.searchParams.get('file') : ''));
  if (url.pathname === '/api/ui-config') return json(200, {});
  if (url.pathname === '/api/index' && url.searchParams.get('path') === '/Games') {
    const list = [];
    for (const n of await readdir(join(tpl, 'Games'))) list.push({ t: 'f', n, p: '/Games/' + n, sz: (await stat(join(tpl, 'Games', n))).size });
    res.writeHead(200, { 'content-type': 'application/x-ndjson' });
    return res.end([{ v: 1 }, ...list, ...MORE_GAMES].map((e) => JSON.stringify(e)).join('\n') + '\n');
  }
  if (url.pathname.startsWith('/api/') || url.pathname.startsWith('/auth/')) return json(404, { error: 'not in this stand-in' });
  const rel = url.pathname === '/media' ? url.searchParams.get('file') || '' : decodeURIComponent(url.pathname);
  const data = await body(rel);
  if (!data) { res.writeHead(404); return res.end(); }
  const type = TYPES[extname(rel).toLowerCase()] || 'application/octet-stream';
  if (req.method === 'HEAD') { res.writeHead(200, { 'content-type': type, 'content-length': data.length }); return res.end(); }
  const m = /bytes=(\d+)-(\d*)/.exec(req.headers.range || '');
  if (m) {
    const start = +m[1], end = m[2] === '' ? data.length - 1 : Math.min(+m[2], data.length - 1);
    res.writeHead(206, { 'content-type': type, 'content-range': `bytes ${start}-${end}/${data.length}`, 'content-length': end - start + 1 });
    return res.end(data.subarray(start, end + 1));
  }
  res.writeHead(200, { 'content-type': type, 'content-length': data.length });
  res.end(data);
});
await new Promise((r) => server.listen(0, '127.0.0.1', r));
const base = `http://${HOST}:${server.address().port}`;
let pass = 0, fail = 0;
const check = (ok, what) => { if (ok) pass++; else { fail++; console.log('FAIL  ' + what); } };
const browser = await chromium.launch({ args: [`--host-resolver-rules=MAP ${HOST} 127.0.0.1`] });

// Requests for anywhere but the stand-in. reached: the request got to the network (aborted here).
// tried: the page asked, whether or not the browser let it out; refused: CSP messages.
const reached = [], tried = [], refused = [];
const IPHONE = 'Mozilla/5.0 (iPhone; CPU iPhone OS 18_1 like Mac OS X) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.1 Mobile/15E148 Safari/604.1';
async function open(path, { userAgent, noLoader } = {}) {
  const ctx = await browser.newContext(userAgent ? { userAgent } : {});
  await ctx.route('**/*', (route) => {
    const u = new URL(route.request().url());
    if (u.hostname === HOST) return route.continue();
    reached.push(u.href);
    return route.abort();
  });
  const offsite = (u) => /^(https?|wss?):$/.test(u.protocol) && u.hostname !== HOST;
  ctx.on('request', (r) => { const u = new URL(r.url()); if (offsite(u)) tried.push({ url: u.href, failure: null }); });
  ctx.on('requestfailed', (r) => { const t = tried.find((x) => x.url === r.url() && !x.failure); if (t) t.failure = r.failure() && r.failure().errorText; });
  const page = await ctx.newPage();
  page.on('console', (m) => { if (/Content Security Policy|Refused to/i.test(m.text())) refused.push(m.text()); });
  page.on('pageerror', (e) => refused.push('pageerror: ' + e.message));
  // the page under test stops before EmulatorJS loads: a stand-in core never runs
  if (noLoader) await page.route('**/EmulatorJS/data/loader.js', (r) => r.abort());
  await page.goto(base + path);
  await page.waitForFunction(() => document.querySelector('#grid .media-card, #grid .note'), null, { timeout: 15000 }).catch(() => {});
  return { ctx, page };
}
const badges = (page) => page.$$eval('#grid .media-card small', (s) => s.map((x) => x.textContent));
const systems = (page) => page.$$eval('#consoleSelect option', (o) => o.map((x) => x.value).filter(Boolean));
// tap the game's card, then EmulatorJS's Start; true once the game runs. ms: how long to wait
async function play(page, name, ms = 60000) {
  await page.evaluate((n) => startGame(games.find((g) => g.name === n)), name);
  await page.waitForSelector('.ejs_start_button', { timeout: 20000 }).catch(() => {});
  await page.click('.ejs_start_button').catch(() => {});
  return page.waitForFunction(() => window.EJS_emulator && window.EJS_emulator.started, null, { timeout: ms }).then(() => true, () => false);
}
const coreFetched = (core) => served.some((s) => s.startsWith('GET ' + CORES + core + '-'));

// --- the template's cores: no N64 or PlayStation core, so no N64 or PlayStation games
{
  const { ctx, page } = await open('/games.html');
  const b = await badges(page), s = await systems(page);
  check(!b.includes('N64') && !b.includes('PS1'), 'no core on the card: no N64 or PS1 game shows: ' + b.join(','));
  check(!s.includes('n64') && !s.includes('psx'), 'and the console filter offers neither: ' + s.join(','));
  check(b.includes('DOOM') && b.includes('SMS') && s.includes('prboom') && s.includes('sms'), 'games whose cores are on the card still show');
  check(/N64 and PlayStation games need an emulator core/.test(await page.textContent('#grid')), 'a note says why they are missing');
  for (const f of ['mupen64plus_next-wasm.data', 'mupen64plus_next-legacy-wasm.data', 'pcsx_rearmed-wasm.data', 'parallel_n64-legacy-wasm.data'])
    check(served.includes('HEAD /media?' + CORES + f), 'the page looked for ' + f);
  // the menu's search links a ROM as /games#play=<path>: a hidden one doesn't start. (A new
  // load: from games.html itself, only the hash would change and the page wouldn't look.)
  await page.goto('about:blank');
  await page.goto(base + '/games.html#play=' + encodeURIComponent('/Games/N64/Moon Walk.z64'));
  await page.waitForSelector('#grid .media-card', { state: 'attached' }).catch(() => {});
  await page.waitForTimeout(1000);
  check(await page.evaluate(() => !running && document.getElementById('emuWrap').style.display !== 'block'), 'a hidden game named in #play= does not start');

  // Freedoom, on the card's prboom core, under the page's policy
  await page.goto(base + '/games.html');
  await page.waitForSelector('#grid .media-card');
  check(await play(page, 'Freedoom'), 'Freedoom starts under the CSP');
  check(coreFetched('prboom') && !served.some((x) => /cdn/.test(x)), 'its core came from the card');
  check(await page.evaluate(() => window.EJS_core) === 'prboom', 'EJS_core is prboom');

  // every system the page can start: EmulatorJS's own getCore() for the EJS_core the page sets
  const plan = await page.evaluate(() => {
    const cores = window.EJS_emulator.getCores();
    const getCore = window.EmulatorJS.prototype.getCore;
    const all = [...new Set([...Object.values(EXT_CORE), ...Object.values(FOLDER_CORE)])];
    const extra = typeof EXTRA_CORES === 'object' ? EXTRA_CORES : {};       // (a page without them fails below)
    const named = typeof EJS_SYSTEM === 'object' ? EJS_SYSTEM : {};
    return {
      lists: { n64: cores.n64, psx: cores.psx },
      extra,
      plan: all.map((sys) => {
        const system = named[sys] || sys;
        const me = { config: { system }, getCores: () => cores, preGetSetting: () => null, getCore };
        return { sys, core: getCore.call(me), extra: !!extra[sys] };
      }),
    };
  });
  for (const { sys, core, extra } of plan.plan) {
    if (extra) continue;
    const both = existsSync(join(tpl, CORES, core + '-wasm.data')) && existsSync(join(tpl, CORES, core + '-legacy-wasm.data'));
    check(both, `${sys} runs on ${core}, and ${core} is on the card template`);
  }
  check(plan.plan.some((p) => p.sys === 'sms' && p.core === 'genesis_plus_gx'), 'Master System runs on genesis_plus_gx');
  for (const sys of ['n64', 'psx'])
    check(JSON.stringify(plan.lists[sys]) === JSON.stringify(plan.extra[sys]), `the page's ${sys} cores are EmulatorJS's: ${plan.lists[sys]}`);
  check(refused.length === 0, 'nothing is refused under the policy: ' + refused.join(' | '));
  await ctx.close();
}

// --- a Master System game: genesis_plus_gx from the card, never smsplus
{
  const { ctx, page } = await open('/games.html');
  check(await play(page, 'Test Card'), 'a Master System game starts');
  check(coreFetched('genesis_plus_gx') && !coreFetched('smsplus'), 'on genesis_plus_gx from the card, not smsplus');
  check(await page.evaluate(() => window.EJS_emulator.getCore(true)) === 'segaMS', 'and EmulatorJS treats it as a Master System game');
  check(refused.length === 0, 'nothing is refused under the policy: ' + refused.join(' | '));
  await ctx.close();
}

// --- cores on the card bring their games back, and the page names the core it found
{
  added = new Set(['mupen64plus_next-wasm.data', 'mupen64plus_next-legacy-wasm.data', 'parallel_n64-wasm.data', 'parallel_n64-legacy-wasm.data']);
  let { ctx, page } = await open('/games.html', { noLoader: true });
  const b = await badges(page), s = await systems(page);
  check(b.includes('N64') && s.includes('n64'), 'an N64 core on the card: N64 games and the filter entry are back');
  check(!b.includes('PS1') && /PlayStation games need/.test(await page.textContent('#grid')), 'PlayStation still has none');
  await page.evaluate(() => startGame(games.find((g) => g.core === 'n64')));
  check(await page.evaluate(() => window.EJS_core) === 'mupen64plus_next', 'EJS_core is mupen64plus_next');
  await ctx.close();

  ({ ctx, page } = await open('/games.html', { noLoader: true, userAgent: IPHONE }));
  await page.evaluate(() => startGame(games.find((g) => g.core === 'n64')));
  check(await page.evaluate(() => window.EJS_core) === 'parallel_n64', 'on an iPhone, parallel_n64 first (EmulatorJS\'s order there)');
  await ctx.close();

  // one build of mupen64plus_next isn't enough: EmulatorJS picks a build by WebGL 2
  added = new Set(['mupen64plus_next-wasm.data', 'parallel_n64-wasm.data', 'parallel_n64-legacy-wasm.data', 'mednafen_psx_hw-wasm.data', 'mednafen_psx_hw-legacy-wasm.data']);
  ({ ctx, page } = await open('/games.html', { noLoader: true }));
  await page.evaluate(() => startGame(games.find((g) => g.core === 'n64')));
  check(await page.evaluate(() => window.EJS_core) === 'parallel_n64', 'half of mupen64plus_next: parallel_n64 instead');
  check((await badges(page)).includes('PS1'), 'mednafen_psx_hw on the card: PS1 games show');
  await ctx.close();
  added = new Set();
  check(refused.length === 0, 'nothing is refused under the policy: ' + refused.join(' | '));
}

// so far, not a single request for another host, not even one the browser refused
check(reached.length === 0 && tried.length === 0, 'nothing was asked of another host: ' + tried.map((t) => t.url).join(' '));

// --- the policy: a core missing from the card, and EmulatorJS's fallback to the CDN
{
  gone = new Set(['prboom-wasm.data', 'prboom-legacy-wasm.data']);
  const { ctx, page } = await open('/games.html');
  await play(page, 'Freedoom', 1);
  await page.waitForFunction(() => /Error downloading core/.test(document.getElementById('emuWrap').textContent), null, { timeout: 20000 }).catch(() => {});
  check(await page.evaluate(() => /Error downloading core/.test(document.getElementById('emuWrap').textContent) && !window.EJS_emulator.started),
        'Freedoom without its core on the card stops at "Error downloading core"');
  check(tried.some((t) => t.url.startsWith('https://cdn.emulatorjs.org/')), 'EmulatorJS did try the CDN (so this tests the policy)');
  check(refused.some((t) => /cdn\.emulatorjs\.org/.test(t) && /connect-src/.test(t)), 'the browser refused it by connect-src');
  const before = reached.length;
  check(await page.evaluate(() => fetch('https://cdn.emulatorjs.org/stable/data/version.json').then(() => 'fetched', () => 'refused')) === 'refused' &&
        reached.length === before, 'a fetch from the page to the CDN is refused by the browser');
  check(reached.length === 0, 'no request reached the network for another host: ' + reached.join(' '));
  check(tried.every((t) => /^https:\/\/cdn\.emulatorjs\.org\//.test(t.url) && /csp/i.test(t.failure || '')), 'each one was stopped by the policy: ' +
        tried.map((t) => t.url + ' ' + t.failure).join(' | '));
  gone = new Set();
  await ctx.close();
}

await browser.close();
server.close();
console.log(`${pass} passed, ${fail} failed`);
process.exit(fail ? 1 : 0);
