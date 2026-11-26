// A tiny ZIM writer for the card tools' tests. It writes just enough of the format for
// nomad-zim.js and zim_indexer.js: the header, the mime list, dirents in URL order, the URL
// and title pointer lists, one uncompressed cluster and an all-zero checksum. The title list
// is the old header one (sorted by namespace, then title), so no X/listing entry is needed.
'use strict';

// entries: [{ ns, url, title, mime, blob }] for content, or [{ ns, url, title, redirect: url }]
// mainUrl: the url of the main page (in namespace C), or none
function writeZim(entries, { mimes = ['text/html', 'text/css'], mainUrl = null } = {}) {
  const sorted = entries.slice().sort((a, b) =>
    a.ns !== b.ns ? (a.ns < b.ns ? -1 : 1) : Buffer.compare(Buffer.from(a.url), Buffer.from(b.url)));
  const urlIndex = new Map(sorted.map((e, i) => [e.ns + '/' + e.url, i]));

  // the one cluster: info byte 1 (uncompressed), then the offset table, then the blobs
  const blobs = sorted.filter(e => !e.redirect).map(e => Buffer.from(e.blob || ''));
  const table = Buffer.alloc((blobs.length + 1) * 4);
  let at = table.length;
  table.writeUInt32LE(at, 0);
  blobs.forEach((b, i) => { at += b.length; table.writeUInt32LE(at, (i + 1) * 4); });
  const cluster = Buffer.concat([Buffer.from([1]), table, ...blobs]);

  const parts = [];
  let size = 80;
  const push = (buf) => { const pos = size; parts.push(buf); size += buf.length; return pos; };

  const mimeListPos = push(Buffer.concat([...mimes.map(m => Buffer.from(m + '\0')), Buffer.from([0])]));
  const direntPos = [];
  let blobNo = 0;
  for (const e of sorted) {
    const tail = Buffer.from(e.url + '\0' + (e.title || '') + '\0');
    let head;
    if (e.redirect) {
      head = Buffer.alloc(12);
      head.writeUInt16LE(0xFFFF, 0);
      head.writeUInt32LE(urlIndex.get(e.ns + '/' + e.redirect), 8);
    } else {
      head = Buffer.alloc(16);
      head.writeUInt16LE(mimes.indexOf(e.mime || 'text/html'), 0);
      head.writeUInt32LE(0, 8);                 // cluster 0
      head.writeUInt32LE(blobNo++, 12);
    }
    head[3] = e.ns.charCodeAt(0);
    direntPos.push(push(Buffer.concat([head, tail])));
  }
  const urlPtr = Buffer.alloc(8 * sorted.length);
  direntPos.forEach((p, i) => urlPtr.writeBigUInt64LE(BigInt(p), i * 8));
  const urlPtrPos = push(urlPtr);

  const byTitle = sorted.map((e, i) => i).sort((a, b) => {
    const ea = sorted[a], eb = sorted[b];
    if (ea.ns !== eb.ns) return ea.ns < eb.ns ? -1 : 1;
    return Buffer.compare(Buffer.from(ea.title || ea.url), Buffer.from(eb.title || eb.url));
  });
  const titlePtr = Buffer.alloc(4 * sorted.length);
  byTitle.forEach((u, i) => titlePtr.writeUInt32LE(u, i * 4));
  const titlePtrPos = push(titlePtr);

  const clusterPtrPos = push(Buffer.alloc(8));
  const clusterPos = push(cluster);
  const checksumPos = push(Buffer.alloc(16));

  const header = Buffer.alloc(80);
  header.writeUInt32LE(0x044D495A, 0);
  header.writeUInt16LE(6, 4);
  header.writeUInt16LE(1, 6);
  header.writeUInt32LE(sorted.length, 24);
  header.writeUInt32LE(1, 28);
  header.writeBigUInt64LE(BigInt(urlPtrPos), 32);
  header.writeBigUInt64LE(BigInt(titlePtrPos), 40);
  header.writeBigUInt64LE(BigInt(clusterPtrPos), 48);
  header.writeBigUInt64LE(BigInt(mimeListPos), 56);
  header.writeUInt32LE(mainUrl === null ? 0xFFFFFFFF : urlIndex.get('C/' + mainUrl), 64);
  header.writeUInt32LE(0xFFFFFFFF, 68);
  header.writeBigUInt64LE(BigInt(checksumPos), 72);
  const zim = Buffer.concat([header, ...parts]);
  zim.writeBigUInt64LE(BigInt(clusterPos), clusterPtrPos);
  return zim;
}

// A small archive with two articles, a redirect, a main page and a stylesheet.
function sampleZim() {
  return writeZim([
    { ns: 'C', url: 'index', title: 'Welcome Home', blob: '<html>home</html>' },
    { ns: 'C', url: 'Albert_Einstein', title: 'Albert Einstein', blob: '<html>physicist</html>' },
    { ns: 'C', url: 'Ray_Charles', title: 'Ray Charles', blob: '<html>musician</html>' },
    { ns: 'C', url: 'Einstein', title: 'Einstein', redirect: 'Albert_Einstein' },
    { ns: 'C', url: 'style.css', title: '', mime: 'text/css', blob: 'p{}' },
  ], { mainUrl: 'index' });
}

module.exports = { writeZim, sampleZim };
