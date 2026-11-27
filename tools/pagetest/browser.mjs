// browser.mjs - how a browser suite gets Playwright's Chromium, or says why it can't.
//
// Playwright is looked up from this folder: tools/pagetest/node_modules first (`npm ci` here
// installs the version package-lock.json pins, which is what CI runs), then wherever else node
// finds it (NODE_PATH, a global install). A PC without it can still run every other suite:
// each browser suite prints SKIP and exits 0. With NOMAD_REQUIRE_BROWSER set (CI sets it to 1)
// that SKIP is a FAIL instead, so a broken install can't pass for a skipped test. A browser
// that is installed but won't start already fails, in chromium.launch().
//
//   import { chromiumOrSkip } from './browser.mjs';        (from tools/setuptest: '../pagetest/browser.mjs')
//   const chromium = chromiumOrSkip('my_test');
import { createRequire } from 'node:module';

const require = createRequire(import.meta.url);

export function chromiumOrSkip(suite) {
  try {
    return require('playwright').chromium;
  } catch (e) {
    const need = process.env.NOMAD_REQUIRE_BROWSER || '';
    if (need !== '' && need !== '0') {
      console.log(`FAIL  ${suite}: Playwright is not installed and NOMAD_REQUIRE_BROWSER=${need} (${e.code || e.message})`);
      process.exit(1);
    }
    console.log(`SKIP  ${suite}: Playwright is not installed`);
    process.exit(0);
  }
}
