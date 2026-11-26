/* nomad-epub-reader.js - epub.html's reader: the book read from the card, pages or scroll,
   contents, bookmarks, read-aloud, and every chapter cleaned by nomad-epub-guard.js first.
   Moved out of epub.html so the page can carry a strict CSP (plan 6.3 §4.3): an inline
   script would need its hash updated on every edit. */
/* theme via shared ThemeManager instead of a local reimplementation */
(function () { try { ThemeManager.applyDarkMode(ThemeManager.getDarkMode()); } catch (e) { } })();
// the book follows too: its frame has its own colours (themeBook below)
window.addEventListener('storage', (ev) => {
    if (ev.key !== ThemeManager.STORAGE_KEY) return;
    ThemeManager.applyDarkMode(ev.newValue === 'true');
    if (rendition) themeBook(rendition);
});

function encodePathSegments(path) {
    if (!path) return '';
    let p = String(path).replace(/\\/g, '/').replace(/\/+/g, '/');
    const leading = p.startsWith('/') ? '/' : '';
    return leading + p.split('/').filter(Boolean).map(s => encodeURIComponent(s)).join('/');
}
function fileUrlDirect(path) { if (!path) return ''; return `/media?file=${encodeURIComponent(normalizePath(path))}`; }

const urlParams = new URLSearchParams(window.location.search);
const bookPath = urlParams.get('path');

if (!bookPath) {
    document.getElementById('epub-viewer').innerHTML = '<p class="error-message">No book chosen. Go back and pick one.</p>';
    document.getElementById('loadingOverlay').classList.add('hidden');
}

const readerTitle = document.getElementById('readerTitle');
const epubViewer = document.getElementById('epub-viewer');
const tocPanel = document.getElementById('tocPanel');
const tocContent = document.getElementById('tocContent');
const tocBtn = document.getElementById('tocBtn');
const closeToc = document.getElementById('closeToc');
const prevBtn = document.getElementById('prevBtn');
const nextBtn = document.getElementById('nextBtn');
const progressInfo = document.getElementById('progressInfo');
const fontUpBtn = document.getElementById('fontSizeUp');
const fontDownBtn = document.getElementById('fontSizeDown');
const viewModeBtn = document.getElementById('viewModeBtn');
const loadingOverlay = document.getElementById('loadingOverlay');

let rendition = null;
let epubBook = null;

// bookmarks and notes (kept on this phone), and reading aloud with the phone's voice
NomadMarks.attach(document.getElementById('marksBtn'), {
    key: () => bookPath,
    title: () => readerTitle.textContent,
    here: () => {
        if (!lastLocation || !lastLocation.start) return null;
        const st = lastLocation.start, ch = chapterOf(st.href), pct = percentAt(lastLocation);
        const page = st.displayed && st.displayed.page ? ', page ' + st.displayed.page : '';
        return { at: st.cfi, order: (st.index || 0) * 10000 + ((st.displayed && st.displayed.page) || 0),
                 label: (ch ? ch.label.trim() : 'Section ' + ((st.index || 0) + 1)) + page + (pct == null ? '' : ' · ' + pct + '%') };
    },
    go: (cfi) => rendition && rendition.display(cfi),
});
const readAloud = NomadReadAloud.attach(document.getElementById('speakBtn'), {
    rendition: () => rendition,
    lang: () => { try { return epubBook.packaging.metadata.language || ''; } catch (e) { return ''; } },
});
let epubFontSize = parseInt(NomadPrefs.raw('nomad_epub_font_pct') || '100');
let epubFlow = NomadPrefs.raw('nomad_epub_flow') || 'paginated';

viewModeBtn.textContent = epubFlow === 'paginated' ? 'Pages' : 'Scroll';

const RESUME_KEY = 'nomad_epub_progress';

function getResumeKey(path) {
    return `${RESUME_KEY}_${encodeURIComponent(normalizePath(path))}`;
}

function saveProgress(path, cfi, percent) {
    try {
        const key = getResumeKey(path);
        NomadPrefs.setRaw(key, JSON.stringify({ cfi, percent, time: Date.now() }));
    } catch (e) {
        console.warn('Failed to save progress', e);
    }
}

function loadProgress(path) {
    try {
        const key = getResumeKey(path);
        const data = NomadPrefs.raw(key);
        return data ? JSON.parse(data) : null;
    } catch (e) {
        return null;
    }
}

// shared by initial load and the view-mode switch so they dont drift:
// makes the rendition, sets font size + dark theme, wires progress tracking
function createEpubRendition(book, flow, isMobile) {
    const r = book.renderTo(epubViewer, {
        width: '100%',
        height: '100%',
        flow,
        spread: isMobile ? 'none' : 'auto',
        minSpreadWidth: isMobile ? 0 : 800
    });

    r.themes.fontSize(`${epubFontSize}%`);
    themeBook(r);

    // Text hidden by moving it far off the page (Standard Ebooks title pages) still
    // counts toward the chapter's width in epub.js and made a title page 84 blank
    // screens long. Take it out of the layout.
    r.hooks.content.register((contents) => {
        try {
            const d = contents.document, w = contents.window;
            for (const el of d.body.querySelectorAll('[class], [id], h1, h2, h3, p, span')) {
                const cs = w.getComputedStyle(el);
                if ((cs.position === 'absolute' || cs.position === 'fixed') &&
                    (parseFloat(cs.left) < -300 || parseFloat(cs.right) < -300 || parseFloat(cs.top) < -300)) {
                    el.style.setProperty('display', 'none', 'important');
                }
            }
        } catch (e) { /* a section we can't read: leave it as it is */ }
    });

    r.on('relocated', (location) => { lastLocation = location; showWhere(location); });
    if (readAloud) readAloud.watch(r);
    wireTurning(r);
    return r;
}

/* The book's dark mode in Nomad's theme colours. epub.js never removes a theme's
   styles, it only swaps a class on the body, so the rules hang off that class and
   toggling dark mode while reading follows along. */
function themeBook(r) {
    const dark = document.body.classList.contains('dark');
    if (dark) {
        const css = getComputedStyle(document.body), tok = (n, d) => (css.getPropertyValue(n) || '').trim() || d;
        r.themes.register('dark', {
            'body.dark': { 'color': tok('--text', '#d0d0d0') + ' !important', 'background': tok('--card', '#0b1220') + ' !important' },
            '.dark p, .dark li, .dark span, .dark div, .dark h1, .dark h2, .dark h3, .dark h4, .dark td': { 'color': tok('--text', '#d0d0d0') + ' !important' },
            '.dark a': { 'color': tok('--primary', '#4aa3ff') + ' !important' }
        });
    }
    r.themes.select(dark ? 'dark' : 'default');
}

/* Chapter name and how far through the book. Each chapter is weighted by its file
   size, plus the page within it. epub.js's exact figure measures every chapter on
   the main thread and froze taps for over a minute on a long book. */
let weights = null;
function chapterWeights() {
    if (weights) return weights;
    const items = (epubBook.spine && epubBook.spine.spineItems) || [];
    const zip = epubBook.archive && epubBook.archive.zip;
    const sizes = items.map((it) => {
        try {
            const path = decodeURIComponent(String(it.url || it.href || '')).replace(/^\//, '');
            const f = zip && (zip.file(path) || zip.file(decodeURIComponent(it.href || '')));
            const n = f && f._data && (f._data.uncompressedSize || f._data.compressedSize);
            return n > 0 ? n : 1;
        } catch (e) { return 1; }
    });
    const total = sizes.reduce((a, b) => a + b, 0) || 1;
    const before = []; let run = 0;
    for (const n of sizes) { before.push(run); run += n; }
    weights = { sizes, before, total };
    return weights;
}
function percentAt(location) {
    const st = location.start, w = chapterWeights();
    if (st.index == null || !w.sizes.length) return null;
    const d = st.displayed || {}, frac = d.total > 1 ? (d.page - 1) / d.total : 0;
    if (location.atEnd) return 100;
    return Math.max(0, Math.min(100, Math.round((w.before[st.index] + w.sizes[st.index] * frac) / w.total * 100)));
}
let lastLocation = null, tocFlat = [];
const baseHref = (h) => String(h || '').split('#')[0].replace(/^\.\//, '');
function chapterOf(href) {
    const h = baseHref(href);
    let hit = null;
    for (const t of tocFlat) { const b = baseHref(t.href); if (b && (h === b || h.endsWith('/' + b) || b.endsWith('/' + h))) { hit = t; break; } }
    return hit;
}
function showWhere(location) {
    if (!location || !location.start) return;
    const ch = chapterOf(location.start.href);
    const pct = percentAt(location);
    const pc = pct == null ? '' : pct + '%';
    progressInfo.querySelector('.ch').textContent = ch ? ch.label.trim() : readerTitle.textContent;
    progressInfo.querySelector('.pc').textContent = pc;
    saveProgress(bookPath, location.start.cfi, pct || 0);
    noteProgress(location, pct);
    tocContent.querySelectorAll('.toc-item').forEach(a => a.classList.toggle('here', !!ch && a.dataset.href === ch.href));
    prevBtn.disabled = !!location.atStart;
    nextBtn.disabled = !!location.atEnd;
}

// how far along, for the Books shelf and the menu's Continue (NomadProgress, nomad-utils.js).
// A finished book opened again at its start stays finished until you turn a page.
function noteProgress(location, pct) {
    if (pct == null) return;
    const was = NomadProgress.get(bookPath);
    if (was && was.done && location.atStart) return;
    const info = { k: 'epub', t: readerTitle.textContent };
    if (location.atEnd) NomadProgress.finish(bookPath, info);
    else NomadProgress.note(bookPath, Object.assign(info, { p: pct / 100, l: pct + '%' }));
}

/* Turning pages. The book is in a frame, so its touches and keys reach this page
   only through rendition.on(). Swipe or tap an edge in Pages mode; arrow keys and
   Page Up/Down anywhere. */
const next = () => rendition && rendition.next();
const prev = () => rendition && rendition.prev();
let swipeX = 0, swipeY = 0, swipedAt = 0;
function startSwipe(e) { const t = e.changedTouches ? e.changedTouches[0] : e; swipeX = t.screenX; swipeY = t.screenY; }
function endSwipe(e) {
    if (epubFlow !== 'paginated') return;
    const t = e.changedTouches ? e.changedTouches[0] : e;
    const dx = t.screenX - swipeX, dy = t.screenY - swipeY;
    if (Math.abs(dx) > 50 && Math.abs(dx) > Math.abs(dy) * 1.5) { swipedAt = Date.now(); dx < 0 ? next() : prev(); }
}
function tapEdge(e) {
    if (epubFlow !== 'paginated' || Date.now() - swipedAt < 400) return;
    if (e.target && e.target.closest && e.target.closest('a')) return;      // a link is a link
    const sel = e.view && e.view.getSelection && e.view.getSelection();
    if (sel && String(sel).length) return;                                   // selecting text
    const box = epubViewer.getBoundingClientRect();
    const frame = e.view && e.view.frameElement ? e.view.frameElement.getBoundingClientRect() : box;
    const x = (frame.left + e.clientX - box.left) / box.width;
    if (x < 0.25) prev(); else if (x > 0.75) next();
}
function wireTurning(r) {
    r.on('touchstart', startSwipe);
    r.on('touchend', endSwipe);
    r.on('click', tapEdge);
    r.on('keydown', onKey);
}
function onKey(e) {
    if (tocPanel.classList.contains('open') && e.key === 'Escape') { closeTocPanel(); return; }
    if (e.key === 'ArrowRight' || e.key === 'PageDown' || (e.key === ' ' && epubFlow === 'paginated')) { e.preventDefault && e.preventDefault(); next(); }
    else if (e.key === 'ArrowLeft' || e.key === 'PageUp') { e.preventDefault && e.preventDefault(); prev(); }
}
document.addEventListener('keydown', onKey);
prevBtn.onclick = prev;
nextBtn.onclick = next;

async function openEpubReader(path) {
    try {
        if (epubBook) {
            try {
                if (rendition) {
                    rendition.destroy();
                    rendition = null;
                }
                epubBook.destroy();
                epubBook = null;
            } catch (destroyErr) {
                console.warn('EPUB: Error destroying old instance:', destroyErr);
                epubBook = null;
                rendition = null;
            }
        }

        const loadingText = loadingOverlay.querySelector('.loading-text');
        loadingOverlay.classList.remove('hidden');
        if (loadingText) loadingText.textContent = 'Opening the book…';

        const fileName = path.split('/').pop();
        readerTitle.textContent = fileName.replace(/\.[^/.]+$/, '').replace(/[_\.]+/g, ' ').trim();

        epubViewer.innerHTML = '';

        const url = fileUrlDirect(path);

        const isMobile = /Android|webOS|iPhone|iPad|iPod|BlackBerry|IEMobile|Opera Mini/i.test(navigator.userAgent);

        // on a P4 the reader's engine stays on the card while this page is in flash
        if (typeof ePub === 'undefined') throw new Error('engine missing');
        epubBook = ePub(url, {
            // a busy Nomad answers 503: wait as it asks and retry, like the PDF and
            // comic readers, instead of failing the book
            requestMethod: async function(url, type) {
                for (let i = 0, wait = 400; ; i++) {
                    const response = await fetch(url, {
                        credentials: 'same-origin',
                        cache: 'no-cache',
                        headers: {
                            'Accept': 'application/epub+zip, application/octet-stream, */*',
                            'Range': ''
                        }
                    });
                    if (response.ok || response.status === 206) return response.blob();
                    if (response.status !== 503 || i >= 6) throw new Error(`HTTP ${response.status}`);
                    const ra = parseFloat(response.headers.get('Retry-After'));
                    await new Promise(r => setTimeout(r, ra > 0 ? ra * 1000 : wait));
                    wait = Math.min(wait * 1.8, 4000);
                }
            }
        });

        // chapters are someone else's pages: no script from them runs (nomad-epub-guard.js)
        NomadEpubGuard.protect(epubBook);

        if (loadingText) loadingText.textContent = 'Opening the book…';

        epubBook.ready.catch(err => {
            console.error('EPUB: book.ready rejected:', err);
        });
        const readyTimeout = new Promise((_, reject) =>
            setTimeout(() => reject(new Error('book.ready timeout after 45s')), 45000)   // a busy Nomad can take 20 s for a big book
        );

        await Promise.race([epubBook.ready, readyTimeout]);

        rendition = createEpubRendition(epubBook, epubFlow, isMobile);
        const progress = loadProgress(path);
        // a book you finished starts again from the top
        const done = (NomadProgress.get(path) || {}).done;
        let startCfi = progress && !done ? progress.cfi : null;
        try {
            if (startCfi) {
                await rendition.display(startCfi);
            } else {
                await rendition.display();
            }
        } catch (displayErr) {
            console.error('EPUB: Display error', displayErr);
            await rendition.display();
        }

        setTimeout(() => loadingOverlay.classList.add('hidden'), 200);


        epubBook.loaded.navigation.then(nav => {
            tocContent.innerHTML = '';
            tocFlat = []; weights = null;
            (nav.toc || []).forEach(c => { tocFlat.push(c); (c.subitems || []).forEach(sub => tocFlat.push(sub)); });
            if (lastLocation) showWhere(lastLocation);
            if (nav.toc && nav.toc.length) {
                nav.toc.forEach(chapter => {
                    const link = document.createElement('a');
                    link.className = 'toc-item';
                    link.textContent = chapter.label;
                    link.dataset.href = chapter.href;
                    link.href = '#';
                    link.onclick = (e) => {
                        e.preventDefault();
                        rendition.display(chapter.href);
                        closeTocPanel();
                    };
                    tocContent.appendChild(link);

                    if (chapter.subitems) {
                        chapter.subitems.forEach(sub => {
                            const subLink = document.createElement('a');
                            subLink.className = 'toc-item toc-sub';
                            subLink.textContent = sub.label;
                            subLink.dataset.href = sub.href;
                            subLink.href = '#';
                            subLink.onclick = (e) => {
                                e.preventDefault();
                                rendition.display(sub.href);
                                closeTocPanel();
                            };
                            tocContent.appendChild(subLink);
                        });
                    }
                });
            } else {
                tocContent.innerHTML = '<p style="padding:12px;color:var(--muted)">No contents list</p>';
            }
        }).catch(navErr => {
            console.error('EPUB: Navigation load failed', navErr);
            tocContent.innerHTML = '<p style="padding:12px;color:var(--muted)">Couldn\'t read the contents list.</p>';
        });

    } catch (err) {
        console.error('EPUB load error', err);
        loadingOverlay.classList.add('hidden');
        const m = String(err && err.message || err);
        epubViewer.innerHTML = '<p class="error-message">' + (m === 'engine missing'
            ? 'The e-book reader is missing from the card. Copy the card files onto it again.'
            : /timeout/i.test(m)
            ? 'The book is taking too long to open. Check you\'re still on ' + NOMAD_NAME + '\'s WiFi, then try again.'
            : /fetch|network/i.test(m) ? 'Lost touch with ' + NOMAD_NAME + '. Check you\'re still on its WiFi, then reload.'
            : 'Couldn\'t open this book. It may be damaged: try copying it to the card again.') + '</p>';
    }
}

// the contents panel: the phone's Back closes it instead of leaving the book (NomadBack)
function openToc() { tocPanel.classList.add('open'); NomadBack.open('epub-toc', () => tocPanel.classList.remove('open')); }
function closeTocPanel() { tocPanel.classList.remove('open'); NomadBack.done('epub-toc'); }
tocBtn.addEventListener('click', () => tocPanel.classList.contains('open') ? closeTocPanel() : openToc());
closeToc.addEventListener('click', closeTocPanel);

viewModeBtn.addEventListener('click', async () => {
    const newFlow = epubFlow === 'paginated' ? 'scrolled-doc' : 'paginated';
    const isMobile = /Android|webOS|iPhone|iPad|iPod|BlackBerry|IEMobile|Opera Mini/i.test(navigator.userAgent);

    // Save the new flow preference
    NomadPrefs.setRaw('nomad_epub_flow', newFlow);
    epubFlow = newFlow;

    // Update button text
    viewModeBtn.textContent = newFlow === 'paginated' ? 'Pages' : 'Scroll';
    viewModeBtn.title = 'Turn pages or scroll';

    // Save current location before switching
    if (rendition && rendition.currentLocation()) {
        const currentCfi = rendition.currentLocation().start.cfi;
        saveProgress(bookPath, currentCfi, (loadProgress(bookPath) || {}).percent || 0);
    }

    // Re-render with new flow mode without page reload
    if (rendition && epubBook) {
        try {
            await rendition.destroy();
            rendition = createEpubRendition(epubBook, newFlow, isMobile);

            // Try to restore location
            const progress = loadProgress(bookPath);
            if (progress && progress.cfi) {
                await rendition.display(progress.cfi);
            } else {
                await rendition.display();
            }
        } catch (err) {
            console.error('Failed to switch view mode:', err);
        }
    } else if (bookPath) {
        openEpubReader(bookPath);
    }
});

fontUpBtn.addEventListener('click', () => {
    epubFontSize = Math.min(200, epubFontSize + 10);
    if (rendition) rendition.themes.fontSize(`${epubFontSize}%`);
    NomadPrefs.setRaw('nomad_epub_font_pct', epubFontSize);
});

fontDownBtn.addEventListener('click', () => {
    epubFontSize = Math.max(80, epubFontSize - 10);
    if (rendition) rendition.themes.fontSize(`${epubFontSize}%`);
    NomadPrefs.setRaw('nomad_epub_font_pct', epubFontSize);
});

// epub.js measures the box once, so it misses the viewport changing when a phone's
// address bar collapses or the phone rotates, leaving blank space to scroll into.
// visualViewport fires when the address bar slides away (window resize does not on
// iOS). Debounced: both fire in bursts and a resize re-lays out the whole chapter.
let resizeTimer = null;
function refitReader() {
    clearTimeout(resizeTimer);
    resizeTimer = setTimeout(() => {
        if (!rendition) return;
        try {
            rendition.resize();
        } catch (e) {
            // a resize during a chapter swap can land mid-teardown; the next
            // one will catch it, and a thrown error here would kill the reader
            console.warn('reader resize skipped:', e);
        }
    }, 150);
}
window.addEventListener('resize', refitReader);
window.addEventListener('orientationchange', refitReader);
if (window.visualViewport) {
    window.visualViewport.addEventListener('resize', refitReader);
}

// swipes on the margins around the book (the frame passes on the rest)
epubViewer.addEventListener('touchstart', startSwipe, { passive: true });
epubViewer.addEventListener('touchend', endSwipe, { passive: true });

if (bookPath) {
    openEpubReader(bookPath);
}
