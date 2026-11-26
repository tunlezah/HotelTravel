#!/usr/bin/env node
// zim_indexer.js loads only the tools' own, hash-checked nomad-zim.js (plan 6.4 §4.3.2, §7.1).
//
//   node tools/card-tools/tests/indexer_test.js
//
// Each case stages the tools exactly as the zip ships them (dev/cardzip.py stage, so python3
// is needed), makes a card in a temporary folder with a tiny ZIM, and runs the indexer on it.
'use strict';
const assert = require('assert');
const fs = require('fs');
const os = require('os');
const path = require('path');
const { spawnSync } = require('child_process');
const { sampleZim } = require('./zimfixture');

const HERE = __dirname;
const TOOLS_SRC = path.resolve(HERE, '..');
const REPO = path.resolve(TOOLS_SRC, '..', '..');
const TEMPLATE_READER = path.join(REPO, 'SD_Card_Template', 'assets', 'nomad-zim.js');

const scratch = fs.mkdtempSync(path.join(os.tmpdir(), 'nomad-indexer-test-'));
process.on('exit', () => fs.rmSync(scratch, { recursive: true, force: true }));
let serial = 0;
const fresh = (name) => path.join(scratch, (serial++) + '-' + name);

// the tools as the zip has them: zim/zim_indexer.js, zim/nomad-zim.js, zim/pins.json, ...
function stageTools() {
  const dir = fresh('tools');
  const r = spawnSync('python3', ['-I', path.join(TOOLS_SRC, 'dev', 'cardzip.py'), 'stage', dir], { encoding: 'utf8' });
  assert.strictEqual(r.status, 0, 'staging failed: ' + r.stdout + r.stderr);
  return dir;
}

// a card with /Archive/test.zim and, if given, its own /assets/nomad-zim.js
function makeCard(cardReader) {
  const card = fresh('card');
  fs.mkdirSync(path.join(card, 'Archive'), { recursive: true });
  fs.writeFileSync(path.join(card, 'Archive', 'test.zim'), sampleZim());
  if (cardReader !== undefined) {
    fs.mkdirSync(path.join(card, 'assets'));
    fs.writeFileSync(path.join(card, 'assets', 'nomad-zim.js'), cardReader);
  }
  return card;
}

// A card reader that, if anything ever runs it, leaves a file behind (and still works as a
// reader, so a run that loads it would otherwise look normal).
function plantedReader(format, markerFile) {
  const first = format === null ? '' : `/* nomad-zim-format: ${format} */\n`;
  return first + `require('fs').writeFileSync(${JSON.stringify(markerFile)}, 'ran');\n` +
    'module.exports = require(' + JSON.stringify(TEMPLATE_READER) + ');\n';
}

function runIndexer(tools, card, env = {}) {
  const e = Object.assign({}, process.env, env);
  if (!('NOMAD_ZIM_JS' in env)) delete e.NOMAD_ZIM_JS;
  const r = spawnSync(process.execPath, [path.join(tools, 'zim', 'zim_indexer.js'), card], { env: e, encoding: 'utf8' });
  r.out = (r.stdout || '') + (r.stderr || '');
  return r;
}

const indexDir = (card) => path.join(card, 'Archive', '.nomad-zim');

const cases = [];
const test = (name, fn) => cases.push([name, fn]);

test('the bundled reader indexes a card, and a planted card reader never runs', () => {
  const tools = stageTools();
  const marker = fresh('planted-ran');
  const card = makeCard(plantedReader(1, marker));
  const r = runIndexer(tools, card);
  assert.strictEqual(r.status, 0, r.out);
  assert.ok(!fs.existsSync(marker), 'the card\'s nomad-zim.js was run');
  assert.ok(r.out.includes('Reader: ' + path.join(tools, 'zim', 'nomad-zim.js')), r.out);
  assert.ok(!r.out.includes('WARNING'), 'same format, so no warning expected:\n' + r.out);
  const manifest = JSON.parse(fs.readFileSync(path.join(indexDir(card), 'manifest.json'), 'utf8'));
  assert.strictEqual(manifest.archives.length, 1);
  assert.strictEqual(manifest.archives[0].mainUrl, 'C/index');
  // Welcome Home, Albert Einstein, Ray Charles, and Einstein (a redirect to Albert Einstein)
  assert.strictEqual(manifest.articleCount, 4);
  const e = fs.readFileSync(path.join(indexDir(card), 'words-e.dat'), 'utf8');
  assert.ok(/^einstein\tAlbert Einstein\t0\t0\t\d+$/m.test(e), e);
  assert.ok(/^einstein\tEinstein\t0\t0\t\d+$/m.test(e), e);
});

test('a card reader with a newer format gets a warning, and still never runs', () => {
  const tools = stageTools();
  const marker = fresh('planted-ran');
  const card = makeCard(plantedReader(99, marker));
  const r = runIndexer(tools, card);
  assert.strictEqual(r.status, 0, r.out);
  assert.ok(!fs.existsSync(marker), 'the card\'s nomad-zim.js was run');
  assert.ok(r.out.includes('newer than these tools (ZIM reader format 99, the tools have 1)'), r.out);
});

test('a card reader with no format line counts as older', () => {
  const tools = stageTools();
  const marker = fresh('planted-ran');
  const card = makeCard(plantedReader(null, marker));
  const r = runIndexer(tools, card);
  assert.strictEqual(r.status, 0, r.out);
  assert.ok(!fs.existsSync(marker), 'the card\'s nomad-zim.js was run');
  assert.ok(r.out.includes('older than these tools (ZIM reader format none, the tools have 1)'), r.out);
});

test('a card reader over 2 MB is not read for its format, and never runs', () => {
  const tools = stageTools();
  const marker = fresh('planted-ran');
  const card = makeCard(plantedReader(99, marker) + '//' + 'x'.repeat(2 * 1024 * 1024) + '\n');
  const r = runIndexer(tools, card);
  assert.strictEqual(r.status, 0, r.out);
  assert.ok(!fs.existsSync(marker), 'the card\'s nomad-zim.js was run');
  assert.ok(r.out.includes('over 2 MB'), r.out);
  assert.ok(!r.out.includes('newer than these tools'), r.out);
});

test('a card with no reader, or a folder in its place, indexes without a warning', () => {
  const tools = stageTools();
  const card = makeCard();
  let r = runIndexer(tools, card);
  assert.strictEqual(r.status, 0, r.out);
  assert.ok(!r.out.includes('WARNING'), r.out);
  const card2 = makeCard();
  fs.mkdirSync(path.join(card2, 'assets', 'nomad-zim.js'), { recursive: true });
  r = runIndexer(tools, card2);
  assert.strictEqual(r.status, 0, r.out);
  assert.ok(!r.out.includes('WARNING'), r.out);
});

test('a tampered bundled reader is refused before it runs, and nothing is written', () => {
  const tools = stageTools();
  const marker = fresh('tamper-ran');
  fs.appendFileSync(path.join(tools, 'zim', 'nomad-zim.js'),
    `\nrequire('fs').writeFileSync(${JSON.stringify(marker)}, 'ran');\n`);
  const card = makeCard();
  const r = runIndexer(tools, card);
  assert.notStrictEqual(r.status, 0, 'the indexer accepted a tampered reader:\n' + r.out);
  assert.ok(r.out.includes('The tools folder is damaged (zim/nomad-zim.js does not match zim/pins.json)'), r.out);
  assert.ok(r.out.includes('Download the tools again'), r.out);
  assert.ok(!fs.existsSync(marker), 'the tampered reader ran');
  assert.ok(!fs.existsSync(path.join(indexDir(card), 'manifest.json')), 'an index was written');
});

test('a missing or broken pins.json is refused', () => {
  for (const [what, write] of [
    ['missing', (p) => fs.unlinkSync(p)],
    ['not JSON', (p) => fs.writeFileSync(p, 'nope')],
    ['no hash for the reader', (p) => fs.writeFileSync(p, '{"fzstd.min.js": "00"}')],
    ['a hash in capitals', (p) => fs.writeFileSync(p, JSON.stringify({ 'nomad-zim.js': 'A'.repeat(64) }))],
  ]) {
    const tools = stageTools();
    write(path.join(tools, 'zim', 'pins.json'));
    const r = runIndexer(tools, makeCard());
    assert.notStrictEqual(r.status, 0, `pins.json ${what} was accepted:\n` + r.out);
    assert.ok(r.out.includes('The tools folder is damaged'), what + ': ' + r.out);
  }
});

test('a missing bundled reader is refused', () => {
  const tools = stageTools();
  fs.unlinkSync(path.join(tools, 'zim', 'nomad-zim.js'));
  const r = runIndexer(tools, makeCard());
  assert.notStrictEqual(r.status, 0, r.out);
  assert.ok(r.out.includes('zim/nomad-zim.js is missing'), r.out);
});

test('NOMAD_ZIM_JS loads a developer copy, with a warning', () => {
  const tools = stageTools();
  const card = makeCard();
  const r = runIndexer(tools, card, { NOMAD_ZIM_JS: TEMPLATE_READER });
  assert.strictEqual(r.status, 0, r.out);
  assert.ok(r.out.includes('WARNING: NOMAD_ZIM_JS is set'), r.out);
  assert.ok(r.out.includes('Reader: ' + TEMPLATE_READER), r.out);
  assert.ok(fs.existsSync(path.join(indexDir(card), 'manifest.json')));
});

test('the template reader carries format 1 on its first line', () => {
  const first = fs.readFileSync(TEMPLATE_READER, 'utf8').split('\n')[0];
  assert.strictEqual(first, '/* nomad-zim-format: 1 */');
});

let failed = 0;
for (const [name, fn] of cases) {
  try { fn(); console.log('ok    ' + name); }
  catch (err) { failed++; console.log('FAIL  ' + name + '\n' + String(err && err.stack || err).replace(/^/gm, '      ')); }
}
console.log(`indexer_test: ${cases.length - failed} passed, ${failed} failed`);
process.exit(failed ? 1 : 0);
