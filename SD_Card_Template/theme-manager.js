// <!-- Version 7 -->
/* Theme manager. The card holds one theme for every device in /.system-theme.json: the
   colours plus an optional "mode" ('dark' or 'auto'). It is everyone's starting point.
   theme-boot.js paints this browser's copy first, then this file fetches the card's once per
   page, updates the copy, and has theme-boot.js (NomadTheme) paint again if it changed.
   A visitor's own choice (the Appearance panel) lives in this browser only and wins over
   the card's theme here; NomadTheme sorts that out. Writing the card's theme needs the
   admin's sign-in. */

const ThemeManager = {
  STORAGE_KEY: 'nomad_dark_mode',          // this browser's own choice: 'true' / 'false' / 'auto' / none
  DEFAULT_KEY: 'nomad_dark_default',       // the card's default, copied here: 'dark' / 'auto' / none
  THEME_STORAGE_KEY: 'nomad_custom_theme', // the card's colours, copied here
  THEME_FILE_PATH: '/.system-theme.json',
  COLOR_KEYS: ['primary', 'primaryDark', 'bgLight', 'cardLight', 'textLight', 'mutedLight',
               'bgDark', 'cardDark', 'textDark', 'mutedDark', 'primaryDarkTheme'],
  // written since the redesign, read when there: the accent colours and which palette it was
  EXTRA_KEYS: ['accent', 'accentDark', 'palette', 'name'],
  MODES: ['light', 'dark', 'auto'],

  init() {
    try {
      this.paint();
      this.sync();
    } catch (e) {
      console.error('[ThemeManager] Init failed:', e);
    }
  },

  // NomadTheme works out the look from what is stored; this has it do that again
  paint() {
    if (window.NomadTheme) NomadTheme.apply();
  },

  // the card's theme file now: an object, null when the card has none, undefined when the
  // card didn't answer (then nothing changes: the copy here is the best there is)
  async fetchCard() {
    try {
      const r = await fetch(this.THEME_FILE_PATH, { cache: 'no-cache' });
      if (r.status === 404) return null;
      if (!r.ok) return undefined;
      const t = await r.json();
      return t && typeof t === 'object' ? t : null;
    } catch (e) {
      return undefined;
    }
  },

  async sync() {
    const file = await this.fetchCard();
    if (file === undefined) return;
    let before = null;
    try { before = localStorage.getItem(this.THEME_STORAGE_KEY) + '|' + localStorage.getItem(this.DEFAULT_KEY); } catch (e) {}
    this.remember(file);
    let after = null;
    try { after = localStorage.getItem(this.THEME_STORAGE_KEY) + '|' + localStorage.getItem(this.DEFAULT_KEY); } catch (e) {}
    // paint again only when the card's theme changed: most page loads change nothing
    if (before !== after || before === null) this.paint();
  },

  // keep this browser's copy matching the card
  remember(file) {
    try {
      const colors = this.colorsOf(file);
      if (colors) localStorage.setItem(this.THEME_STORAGE_KEY, JSON.stringify(colors));
      else localStorage.removeItem(this.THEME_STORAGE_KEY);
      const mode = file && (file.mode === 'dark' || file.mode === 'auto') ? file.mode : '';
      if (mode) localStorage.setItem(this.DEFAULT_KEY, mode);
      else localStorage.removeItem(this.DEFAULT_KEY);
    } catch (e) {}
  },

  colorsOf(file) {
    if (!file || !file.primary) return null;
    const c = {};
    for (const k of this.COLOR_KEYS.concat(this.EXTRA_KEYS)) if (file[k]) c[k] = file[k];
    return c;
  },

  modeOf(file) {
    return file && (file.mode === 'dark' || file.mode === 'auto') ? file.mode : 'light';
  },

  getDarkMode() {
    if (window.nomadIsDark) return window.nomadIsDark();
    try { return localStorage.getItem(this.STORAGE_KEY) === 'true'; } catch (e) { return false; }
  },

  // this browser's own choice, from a sun/moon button
  setDarkMode(isDark) {
    if (window.NomadTheme) { NomadTheme.setMode(isDark ? 'dark' : 'light'); return; }
    try { localStorage.setItem(this.STORAGE_KEY, isDark ? 'true' : 'false'); } catch (e) {}
  },

  // back to the card's default on this browser
  clearOwnDarkMode() {
    if (window.NomadTheme) { NomadTheme.setMode(''); return; }
    try { localStorage.removeItem(this.STORAGE_KEY); } catch (e) {}
  },

  hasOwnDarkMode() {
    try { const v = localStorage.getItem(this.STORAGE_KEY); return v === 'true' || v === 'false' || v === 'auto'; } catch (e) { return false; }
  },

  // dark or light on this page, as stored (NomadTheme also tells pages through nomad-dark)
  applyDarkMode() {
    this.paint();
  },

  toggleDarkMode() {
    if (window.NomadTheme) NomadTheme.toggle();
    else this.setDarkMode(!this.getDarkMode());
  },

  // Writing the theme file needs admin (root dotfile, same rule as /config). Its cookie goes
  // with X-Nomad-Admin (NomadAdmin, nomad-utils.js), or this tab's token from firmware before
  // cookies.
  adminHeaders() {
    if (typeof NomadAdmin !== 'undefined') return NomadAdmin.headers();
    const h = { 'X-Nomad-Admin': '1' };
    try { const t = sessionStorage.getItem('nomad_admin_token'); if (t) h['X-Admin-Token'] = t; } catch (e) {}
    return h;
  },

  name() { return (window.NOMAD_BRAND && NOMAD_BRAND.name) || 'Travel'; },

  why(status) {
    return status === 401 ? 'Sign in to the admin page first.' : `${this.name()} didn't save it (HTTP ${status}).`;
  },

  // one whole-file write (/save goes through the config writer), or delete when empty
  async writeCard(file) {
    try {
      const empty = !file || !Object.keys(file).length;
      const r = empty
        ? await fetch('/delete', { method: 'POST', headers: Object.assign({ 'Content-Type': 'application/x-www-form-urlencoded' }, this.adminHeaders()),
            body: new URLSearchParams({ filename: this.THEME_FILE_PATH }) })
        : await fetch('/save', { method: 'POST', headers: Object.assign({ 'Content-Type': 'application/x-www-form-urlencoded' }, this.adminHeaders()),
            body: new URLSearchParams({ filename: this.THEME_FILE_PATH, content: JSON.stringify(file, null, 2) }) });
      if (r.ok || (empty && r.status === 404)) { this.remember(empty ? null : file); this.paint(); return { ok: true }; }
      return { ok: false, msg: this.why(r.status) };
    } catch (e) {
      return { ok: false, msg: `Couldn't reach ${this.name()}.` };
    }
  },

  // the colours for every device; the dark mode default already on the card is kept
  async saveThemeToServer(colors) {
    const file = await this.fetchCard();
    if (file === undefined) return { success: false, message: `Couldn't reach ${this.name()}. Nothing was saved.` };
    const next = Object.assign({}, this.colorsOf(colors) || {});
    if (this.modeOf(file) !== 'light') next.mode = this.modeOf(file);
    const r = await this.writeCard(next);
    if (!r.ok) return { success: false, message: r.msg };
    return { success: true, message: 'Saved for every device.' };
  },

  saveThemeToStorage(colors) {
    return this.saveThemeToServer(colors);
  },

  // "Save as everyone's default" (the Appearance panel): a palette and a mode in one write.
  // The built-in blue in light mode is saved as no file at all, like a reset.
  async saveCardDefault(palette, mode) {
    if (!this.MODES.includes(mode)) mode = 'light';
    const plain = !palette || (palette.id === 'blue' && !palette.custom);
    const next = plain ? {} : Object.assign({}, NomadTheme.toCard(palette));
    if (mode !== 'light') next.mode = mode;
    const r = await this.writeCard(next);
    return r.ok ? { success: true, message: 'Saved. Every device without its own choice now starts with this.' }
                : { success: false, message: r.msg };
  },

  // what dark mode starts as on every device: 'light', 'dark' or 'auto' (follow the device)
  async setDefaultMode(mode) {
    if (!this.MODES.includes(mode)) return { success: false, message: 'Unknown mode.' };
    const file = await this.fetchCard();
    if (file === undefined) return { success: false, message: `Couldn't reach ${this.name()}. Nothing was saved.` };
    const next = Object.assign({}, this.colorsOf(file) || {});
    if (mode !== 'light') next.mode = mode;
    const r = await this.writeCard(next);
    if (!r.ok) return { success: false, message: r.msg };
    return { success: true, message: 'Saved.' };
  },

  // the default colours back; the dark mode default stays as it is
  async resetTheme() {
    const file = await this.fetchCard();
    if (file === undefined) return { success: false, message: `Couldn't reach ${this.name()}. Nothing was changed.` };
    const next = this.modeOf(file) !== 'light' ? { mode: this.modeOf(file) } : null;
    const r = await this.writeCard(next);
    if (!r.ok) return { success: false, message: r.msg };
    return { success: true, message: 'Default colours restored on every device.' };
  },

  async loadThemeFromServer() {
    const file = await this.fetchCard();
    return file === undefined ? null : this.colorsOf(file);
  },

  loadThemeFromStorage() {
    try {
      const stored = localStorage.getItem(this.THEME_STORAGE_KEY);
      return stored ? this.colorsOf(JSON.parse(stored)) : null;
    } catch (e) {
      return null;
    }
  },

  // show these colours on this page without keeping them (the old Theme Customizer's
  // previews); null shows the built-in blue
  applyThemeColors(colors) {
    if (!window.NomadTheme) return;
    NomadTheme.preview(colors ? NomadTheme.fromCard(colors) : NomadTheme.byId('blue'));
  },

  // the older themes, for More palettes: fetched only when someone opens that list
  async loadThemes() {
    try {
      const response = await fetch('/default-themes.json');
      if (!response.ok) throw new Error('HTTP ' + response.status);
      const data = await response.json();
      return data.themes || [];
    } catch (error) {
      console.error('[ThemeManager] Load themes error:', error);
      return [];
    }
  }
};

if (typeof window !== 'undefined') {
  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', () => ThemeManager.init());
  } else {
    ThemeManager.init();
  }
}
