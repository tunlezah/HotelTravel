# Sceptic C2: review of guides 10 (web shell) and 09 (device screen)

Baseline `ecaa43cd209c3cfedd163482529b4a0f952d3acd`. Reviewer's private copies and scripts:
`/tmp/claude-0/-home-user-travel/0e8f1b1d-e67c-5d5a-a860-4bf3e8a5e6de/scratchpad/sceptics/C2`.
The asset graph is sceptic C's (`reviews/sceptic-C-books-shell-screen-docs.md` section 0, scripts in
`.../sceptics/C/work/`), reused, not rebuilt. Nothing in the repository was changed except this file.

Settled decisions this review holds the guides to (sceptic D Part 3, sceptic E Job 1): `/api/menu`
stays and answers all six old keys `false`; unknown `/api/*` routes get a JSON 404; removed page
files are refused by the firmware; one release whose firmware raises the remove limit; the old
card's `admin.html`, `admin.js`, `nomad-utils.js` must keep working against the new firmware long
enough to install the interface update.

Status: **in progress**. Sections are appended as each check is finished.

---

## 1. Guide 10's asset table against the independent graph (check 1)

**Result: they agree on every row. No deleted asset is loaded by a kept page. No BLOCKER.**

Script `C2/cmp_table.py` reads every row of guide 10's asset table (`10:126-157`), takes the
**bold** (kept) loaders, and compares them with the kept files that point at the asset in sceptic
C's `graph.json` (structured loads plus whole-token brute force). 46 asset names, one difference:

| Asset | Guide 10 kept loaders | Graph kept loaders | Who is right |
|---|---|---|---|
| `nomad-crypto.js` | `admin.html:1400`, `nomad-utils.js:369` | adds `admin.js:328` | the guide: `admin.js:328` is the comment "NomadCrypto ... is in /assets/nomad-crypto.js, loaded before this file", not a load |

On the removed side the graph adds four loaders the guide leaves out of its "Loaded by" column
(`nomad-epub-reader.js:2,300` -> `nomad-epub-guard.js`; `nomad-xlate.js:10,22` -> `nomad-zim.js`;
`archive.html:2181,2198` -> `zim-frame.js`; `comics.html:687` -> `libunrar.js`). All four are
comments in files that are deleted anyway; no effect on any verdict.

Every row's verdict matches the graph's reach set (sceptic C section 0): the 8 kept assets are
exactly the 8 the graph reaches from kept roots, plus `nomad-zim.js`, reached only through
`menu.html:340`, which guide 10 step 4.1.6 deletes (and which is inside `try/catch`,
`menu.html:339-352`, so even an implementer who deletes the asset first does not break search).

