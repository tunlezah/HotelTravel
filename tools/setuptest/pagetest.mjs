// pagetest.mjs - the /setup page's crypto and password rules (plan 6.1 §7).
//
//   node tools/setuptest/pagetest.mjs
//
// The page lives in the firmware (NomadSetupPage.h). Its CRYPTO block is assets/nomad-crypto.js's NomadCrypto
// copied verbatim, so it must give the same PBKDF2 and HMAC as Python's hashlib; its RULES block
// must be byte-identical to admin.js's (once admin.js has one).
import { readFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const root = join(dirname(fileURLToPath(import.meta.url)), '..', '..');
const page = readFileSync(join(root, 'firmware/JcorpNomadProject/NomadSetupPage.h'), 'utf8');
const adminJs = readFileSync(join(root, 'SD_Card_Template/admin.js'), 'utf8');
// NomadCrypto moved out of admin.js into its own file (plan 6.3 step 8)
const cryptoJs = readFileSync(join(root, 'SD_Card_Template/assets/nomad-crypto.js'), 'utf8');
const block = (src, name) => {
  const m = src.match(new RegExp('/\\*' + name + '-BEGIN\\*/([\\s\\S]*?)/\\*' + name + '-END\\*/'));
  return m ? m[1] : null;
};
let pass = 0, fail = 0;
const check = (ok, what) => { if (ok) pass++; else { fail++; console.log('FAIL  ' + what); } };

const crypto = block(page, 'CRYPTO');
check(crypto !== null, 'the page has a CRYPTO block');
const NomadCrypto = new Function(crypto + '\nreturn NomadCrypto;')();
const bytes = (a, b) => Uint8Array.from({ length: b - a }, (_, i) => a + i);
const H = NomadCrypto.hex, U = NomadCrypto.utf8;
check(H(NomadCrypto.pbkdf2(U('passwd'), U('salt'), 1)) === '55ac046e56e3089fec1691c22544b605f94185216dde0465e68b9d57c20dacbc',
      'PBKDF2(passwd, salt, 1)');
const k = NomadCrypto.pbkdf2(U('correct horse battery'), bytes(0, 16), 10000);
check(H(k) === '5fe0c82de56e5fd98d1c202f10378395aaae0985130fbadd92465776c0b297f4', 'PBKDF2 at 10,000 rounds');
check(H(NomadCrypto.hmac(k, bytes(16, 32))) === 'b0b5dce4dcd5410232ef6d137da3937e5668dec67a3efaebad128c3505478d56', 'HMAC with that key');
check(cryptoJs.includes(crypto.trim()), "the page's crypto is assets/nomad-crypto.js's, verbatim");

const rules = block(page, 'RULES');
check(rules !== null, 'the page has a RULES block');
const adminRules = block(adminJs, 'RULES');
if (adminRules !== null) check(adminRules === rules, 'the RULES blocks in NomadSetupPage.h and admin.js are byte-identical');
const nomadPwProblem = new Function(rules + '\nreturn nomadPwProblem;')();
const ok = (pw, ssid, wifi) => nomadPwProblem(pw, ssid || '', wifi || '') === null;
check(!ok('short'), 'under 10 characters refused');
check(!ok('a'.repeat(65)), 'over 64 refused');
check(!ok('NomadNomad'), 'a common one refused, any case');
check(!ok('1234567890'), 'digits refused');
check(!ok('zzzzzzzzzzzz'), 'one character repeated refused');
check(!ok('MyHomeNomad1', 'myhomenomad1'), 'the WiFi name refused');
check(!ok('kmpx-rtqe-wnab', 'Nomad', 'kmpx-rtqe-wnab'), 'the WiFi password refused');
check(ok('purple lantern river mug'), 'four words accepted');
check(ok('kmpx-rtqe-wnab', 'Nomad', 'other-password'), 'a strong one accepted');

console.log(`${pass} passed, ${fail} failed`);
process.exit(fail ? 1 : 0);
