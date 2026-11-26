// links_test.mjs - the link and URL filters in the card's pages, run on a PC (plan 6.3 §7).
//
//   node tools/pagetest/links_test.mjs
//
// The code under test is cut out of the shipped files between "nomad-test: <name>" and
// "end nomad-test" markers, so what runs here is exactly what phones get.
import { readFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const tpl = join(dirname(fileURLToPath(import.meta.url)), '..', '..', 'SD_Card_Template');
function extract(file, name) {
  const src = readFileSync(join(tpl, file), 'utf8');
  const m = src.match(new RegExp('/\\* nomad-test: ' + name + ' \\*/([\\s\\S]*?)/\\* end nomad-test \\*/'));
  if (!m) throw new Error(`no nomad-test block "${name}" in ${file}`);
  return new Function(m[1] + `\nreturn ${name};`)();
}

let pass = 0, fail = 0;
const check = (ok, what) => { if (ok) pass++; else { fail++; console.log('FAIL  ' + what); } };

// workshop.html: readme links
const safeLink = extract('workshop.html', 'safeLink');
for (const u of ['https://x.example/a?b=c', 'http://x', '/Files/a.stl', '#s', 'notes.md', 'sub/dir/x.png',
                 'mailto:a@b.c', 'HTTPS://X', '//cdn.example/x', '?q=1'])
  check(safeLink(u) === u, `safeLink keeps ${JSON.stringify(u)}`);
for (const u of ['\x01javascript:alert(1)', ' javascript:alert(1)', 'JaVaScRiPt:alert(1)', 'javascript:alert(1)',
                 'java\tscript:alert(1)', 'data:text/html,<script>1</script>', 'vbscript:x', 'blob:x',
                 'file:///etc/passwd', 'javascript\x00:x', 'a b', '\x7fjavascript:x'])
  check(safeLink(u) === null, `safeLink refuses ${JSON.stringify(u)}`);

// assets/nomad-epub-guard.js: URLs a book chapter may not keep
const scriptUrl = extract('assets/nomad-epub-guard.js', 'scriptUrl');
for (const u of ['javascript:x', 'java\tscript:x', '\x00javascript:x', ' JAVASCRIPT:x', 'vbscript:x',
                 'data:image/svg+xml,<svg/>', 'data:text/html,x', 'DATA:TEXT/HTML,x', 'data:application/xhtml+xml,x',
                 'data:text/xml,x', 'data:application/xml,x', 'j\na\nv\na\ns\nc\nr\ni\np\nt:x'])
  check(scriptUrl(u) === true, `scriptUrl flags ${JSON.stringify(u)}`);
for (const u of ['data:image/png;base64,AAAA', 'chapter2.xhtml#n1', 'https://x', '../images/a.jpg', '#fn1', ''])
  check(scriptUrl(u) === false, `scriptUrl lets ${JSON.stringify(u)} through`);

console.log(`${pass} passed, ${fail} failed`);
process.exit(fail ? 1 : 0);
