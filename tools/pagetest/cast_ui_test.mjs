// Play on TV's page side (SD_Card_Template/assets/nomad-cast.js, docs/play-on-tv.md) in a real
// browser, against a stub of /api/cast/*: off means no TV button; on, the button lists the TVs,
// a pick sends the film, the place, the subtitle and the cover, the phone's player stops, the
// remote follows the TV and sends its buttons, the TV's place is saved as the phone's, Next
// episode casts the next one, and Stop stops. The page under test is served by this script
// (never shipped): Plyr from the card, NomadCast.init with hooks that record their calls.
import { createServer } from 'node:http';
import { readFile } from 'node:fs/promises';
import { createRequire } from 'node:module';
import { dirname, extname, join, normalize } from 'node:path';
import { fileURLToPath } from 'node:url';

const require = createRequire(import.meta.url);
let chromium;
try { ({ chromium } = require('playwright')); } catch (e) {
  console.log('SKIP  cast_ui_test: Playwright is not installed'); process.exit(0);
}

const tpl = normalize(join(dirname(fileURLToPath(import.meta.url)), '..', '..', 'SD_Card_Template'));
const TYPES = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css', '.json': 'application/json', '.svg': 'image/svg+xml', '.png': 'image/png' };

const PAGE = `<!DOCTYPE html><html><head><meta charset="utf-8"><title>cast test</title>
<link rel="stylesheet" href="/assets/plyr.css"><link rel="stylesheet" href="/master.css">
<script src="/theme-boot.js?v=11"></script><script src="/nomad-icons.js?v=1"></script>
<script src="/nomad-utils.js?v=55"></script><script src="/assets/nomad-cast.js?v=1"></script>
<script>document.addEventListener('DOMContentLoaded', () => NomadPlyr.ready());</script>
<script src="/assets/plyr.min.js"></script></head><body>
<button id="tvButton" data-cast style="display:none">Play on TV</button>
<video id="v" controls playsinline></video>
<script>
window.calls = [];
const film = { path: '/Shows/Show/S01E01.mp4', title: 'Show \\u00b7 One', cover: '/Shows/Show/poster.jpg',
               subs: [{ path: '/Shows/Show/S01E01.en.srt', label: 'EN' }, { path: '/Shows/Show/S01E01.fr.vtt', label: 'FR' }] };
const second = { path: '/Shows/Show/S01E02.mp4', title: 'Show \\u00b7 Two', cover: '', subs: [] };
window.captionsOn = true;
NomadCast.init({
  item: () => film,
  start: () => 61.7,
  subsOn: () => window.captionsOn,
  subIndex: () => 1,
  pausePhone: () => calls.push(['pausePhone']),
  record: (p, pos, dur) => calls.push(['record', p, Math.round(pos), Math.round(dur)]),
  next: (p) => p === film.path ? second : null,
});
(async () => {
  window.player = await NomadPlyr.create(document.getElementById('v'), { captions: { update: true } });
  NomadCast.attach(window.player);
  window.ready = true;
})();
document.getElementById('tvButton').onclick = () => NomadCast.open(film, 0, false);
</script></body></html>`;

// the TV, as Travel would report it
const tv = { enabled: true, posts: [], devicesAsked: 0, status: { enabled: true, state: 'idle', busy: false, error: '', file: '', title: '', time: 0, duration: 0, volume: 0.5, volKnown: true, muted: false, hasSubs: false, subs: false } };
const devices = [{ name: 'Hotel TV', model: 'Chromecast', ip: '192.168.8.120' }];

const server = createServer((req, res) => {
  let body = '';
  req.on('data', (c) => { body += c; });
  req.on('end', async () => {
    const url = new URL(req.url, 'http://x');
    const json = (code, o) => { res.writeHead(code, { 'content-type': 'application/json' }); res.end(JSON.stringify(o)); };
    if (url.pathname === '/__cast_test.html') { res.writeHead(200, { 'content-type': 'text/html' }); return res.end(PAGE); }
    if (url.pathname === '/api/cast/status') return json(200, tv.enabled ? tv.status : { enabled: false, reason: 'off' });
    if (url.pathname === '/api/cast/devices') {
      tv.devicesAsked++;
      return json(200, { enabled: true, devices: tv.devicesAsked < 2 ? [] : devices, scanning: tv.devicesAsked < 2 });
    }
    if (url.pathname === '/api/cast/play' || url.pathname === '/api/cast/control') {
      const p = new URLSearchParams(body);
      const b = JSON.parse(p.get('body') || '{}');
      tv.posts.push({ url: url.pathname, body: b, type: req.headers['content-type'] });
      if (url.pathname === '/api/cast/play') {
        if (b.device !== '192.168.8.120') return json(404, { error: "That TV isn't on the list. Search again." });
        Object.assign(tv.status, { state: 'playing', file: b.file, title: b.title, time: b.start, duration: 1500,
                                   device: { name: 'Hotel TV', ip: b.device }, hasSubs: !!b.sub, subs: !!b.subOn });
      } else if (b.cmd === 'pause') tv.status.state = 'paused';
      else if (b.cmd === 'play') tv.status.state = 'playing';
      else if (b.cmd === 'seek') tv.status.time = b.t;
      else if (b.cmd === 'stop') tv.status.state = 'idle';
      else if (b.cmd === 'subs') tv.status.subs = !!b.on;
      return json(202, { ok: true });
    }
    if (url.pathname.startsWith('/api/') || url.pathname === '/settings') return json(404, {});
    if (req.method !== 'GET') { res.writeHead(404); return res.end(); }
    const file = normalize(join(tpl, decodeURIComponent(url.pathname)));
    if (!file.startsWith(tpl)) { res.writeHead(403); return res.end(); }
    try { const data = await readFile(file); res.writeHead(200, { 'content-type': TYPES[extname(file)] || 'application/octet-stream' }); res.end(data); }
    catch (e) { res.writeHead(404); res.end(); }
  });
});
await new Promise((r) => server.listen(0, '127.0.0.1', r));
const base = `http://127.0.0.1:${server.address().port}`;
let pass = 0, fail = 0;
const check = (ok, what) => { if (ok) pass++; else { fail++; console.log('FAIL  cast_ui_test: ' + what); } };
const browser = await chromium.launch();
const errors = [];

async function open() {
  const page = await browser.newPage({ viewport: { width: 390, height: 844 } });
  page.on('pageerror', (e) => errors.push(String(e)));
  await page.goto(base + '/__cast_test.html');
  await page.waitForFunction(() => window.ready === true, null, { timeout: 10000 });
  await page.waitForTimeout(300);
  return page;
}
const last = (u) => [...tv.posts].reverse().find((p) => p.url === u);
// CAST_SHOTS=dir saves what the TV list and the remote look like
const shot = async (page, name) => { if (process.env.CAST_SHOTS) await page.screenshot({ path: join(process.env.CAST_SHOTS, name + '.png') }); };

// off: no TV button, the popup's button stays hidden
tv.enabled = false;
{
  const page = await open();
  check(await page.locator('.nomad-cast-btn').count() === 0, 'no TV button while Play on TV is off');
  check(!(await page.locator('#tvButton').isVisible()), "the popup's Play on TV stays hidden while off");
  await page.close();
}

// on
tv.enabled = true;
{
  const page = await open();
  check(await page.locator('.plyr .nomad-cast-btn').count() === 1, 'the TV button is in the player controls');
  check(await page.locator('#tvButton').isVisible(), "the popup's Play on TV shows");
  await page.locator('.plyr .nomad-cast-btn').click();
  await page.waitForSelector('.nc-sheet[role=dialog]');
  check(/Looking for TVs/.test(await page.locator('.nc-note').textContent()), 'says it is looking while Travel searches');
  await page.waitForSelector('.nc-dev[data-ip="192.168.8.120"]', { timeout: 5000 });
  check(tv.devicesAsked >= 2, 'asked again while the search ran');
  check(/Hotel TV/.test(await page.locator('.nc-dev').first().textContent()), 'lists the TV by name');
  await shot(page, 'cast-list');
  await page.locator('.nc-dev').first().click();
  await page.waitForSelector('.nc-remote', { state: 'visible' });
  const p = last('/api/cast/play');
  check(p && p.type && p.type.startsWith('application/x-www-form-urlencoded'), 'play posts the firmware form style (body=JSON)');
  check(p && p.body.device === '192.168.8.120' && p.body.file === '/Shows/Show/S01E01.mp4', 'play names the TV and the film');
  check(p && p.body.start === 61, 'play starts where the phone is (whole seconds)');
  check(p && p.body.sub === '/Shows/Show/S01E01.fr.vtt' && p.body.subName === 'FR' && p.body.subOn === true, 'play sends the subtitle the phone shows, on');
  check(p && p.body.image === '/Shows/Show/poster.jpg' && p.body.title === 'Show · One', 'play sends the title and cover');
  check((await page.evaluate(() => calls)).some((c) => c[0] === 'pausePhone'), "the phone's player is stopped");
  check(await page.locator('.nc-sheet[role=dialog]').count() === 0, 'the TV list closes');
  await page.waitForFunction(() => /Playing/.test(document.querySelector('.nc-state').textContent), null, { timeout: 5000 });
  check(/On Hotel TV/.test(await page.locator('.nc-remote .nc-h').textContent()), 'the remote names the TV');
  check(/Show · One/.test(await page.locator('.nc-remote .nc-sub').textContent()), 'the remote names the film');
  check((await page.locator('.nc-remote .nc-big.primary').getAttribute('aria-label')) === 'Pause', 'playing: the big button pauses');
  check(await page.locator('.nc-remote button', { hasText: 'Subtitles off' }).isVisible(), 'subtitles on: a button to turn them off');
  await shot(page, 'cast-remote');

  // the TV's place is saved as the phone's
  await page.waitForFunction(() => calls.some((c) => c[0] === 'record'), null, { timeout: 6000 });
  const rec = (await page.evaluate(() => calls)).find((c) => c[0] === 'record');
  check(rec && rec[1] === '/Shows/Show/S01E01.mp4' && rec[3] === 1500 && rec[2] >= 61, "the TV's place is saved for the film");

  await page.locator('.nc-remote .nc-big.primary').click();
  await page.waitForTimeout(200);
  check(last('/api/cast/control').body.cmd === 'pause', 'the big button sends pause');
  await page.waitForFunction(() => /Paused/.test(document.querySelector('.nc-state').textContent), null, { timeout: 5000 });
  await page.locator('.nc-remote button[aria-label="Forward 30 seconds"]').click();
  await page.waitForTimeout(200);
  const fwd = last('/api/cast/control').body;
  check(fwd.cmd === 'seek' && fwd.t >= 91 && fwd.t <= 93, 'forward 30 s seeks from the TV\'s place');
  await page.locator('.nc-remote button', { hasText: 'Subtitles off' }).click();
  await page.waitForTimeout(200);
  check(last('/api/cast/control').body.cmd === 'subs' && last('/api/cast/control').body.on === false, 'subtitles off');
  await page.locator('.nc-remote input[aria-label="TV volume"]').fill('0.3');
  await page.locator('.nc-remote input[aria-label="TV volume"]').dispatchEvent('change');
  await page.waitForTimeout(200);
  check(last('/api/cast/control').body.cmd === 'volume' && Math.abs(last('/api/cast/control').body.level - 0.3) < 0.01, 'the volume');

  // hidden: a small button brings it back
  await page.locator('.nc-remote .nc-x').click();
  await page.waitForSelector('.nc-mini', { state: 'visible' });
  check(/Hotel TV/.test(await page.locator('.nc-mini').textContent()), 'the small button says where it plays');
  await shot(page, 'cast-mini');
  await page.locator('.nc-mini').click();
  await page.waitForSelector('.nc-remote', { state: 'visible' });

  // the episode ends on the TV: Next on TV casts the next one, from the start, to the same TV
  tv.status.state = 'ended';
  await page.waitForSelector('.nc-remote button:has-text("Next on TV")', { state: 'visible', timeout: 5000 });
  const ended = (await page.evaluate(() => calls)).filter((c) => c[0] === 'record').pop();
  check(ended && ended[2] === 1500, 'the end is saved as the end');
  await page.locator('.nc-remote button:has-text("Next on TV")').click();
  await page.waitForTimeout(300);
  const nx = last('/api/cast/play').body;
  check(nx.file === '/Shows/Show/S01E02.mp4' && nx.start === 0 && nx.device === '192.168.8.120' && !nx.sub, 'next episode on the same TV, from the start');

  // Stop
  await page.waitForFunction(() => /Playing/.test(document.querySelector('.nc-state').textContent), null, { timeout: 5000 });
  await page.locator('.nc-remote button.danger').click();
  await page.waitForTimeout(300);
  check(last('/api/cast/control').body.cmd === 'stop', 'Stop sends stop');
  check(!(await page.locator('.nc-remote').isVisible()), 'the remote goes');
  check(!(await page.locator('.nc-mini').isVisible()), 'and no small button stays');
  await page.close();
}

// from the popup: the saved place, the subtitle loaded but off; a refused TV shows why
{
  Object.assign(tv.status, { state: 'idle', file: '', title: '' });
  tv.devicesAsked = 5;
  const page = await open();
  await page.evaluate(() => { window.captionsOn = false; });
  await page.locator('#tvButton').click();
  await page.waitForSelector('.nc-dev');
  devices[0].ip = '192.168.8.99';   // a TV Travel no longer lists
  await page.locator('.nc-btn', { hasText: 'Search again' }).click();
  await page.waitForSelector('.nc-dev[data-ip="192.168.8.99"]');
  await page.locator('.nc-dev').first().click();
  await page.waitForFunction(() => /isn't on the list/.test((document.querySelector('.nc-note') || {}).textContent || ''), null, { timeout: 5000 });
  check(true, 'a refused TV shows why');
  const p = last('/api/cast/play').body;
  check(p.start === 0 && p.sub === '/Shows/Show/S01E01.en.srt' && p.subOn === false, 'from the popup: the first subtitle, loaded but off');
  devices[0].ip = '192.168.8.120';
  await page.close();
}

// a page opened while something of ours plays shows the small button
{
  Object.assign(tv.status, { state: 'playing', file: '/Shows/Show/S01E01.mp4', title: 'Show · One', time: 10, duration: 1500, device: { name: 'Hotel TV', ip: '192.168.8.120' } });
  const page = await open();
  await page.waitForSelector('.nc-mini', { state: 'visible', timeout: 5000 });
  check(true, 'a page opened mid-film shows the small button');
  await page.close();
}

check(errors.length === 0, 'no page errors: ' + errors.join(' | '));
await browser.close();
server.close();
console.log(`${pass} passed, ${fail} failed`);
process.exit(fail ? 1 : 0);
