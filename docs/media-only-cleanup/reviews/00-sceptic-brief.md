# The sceptic's brief

You are reviewing removal guides that other agents wrote. **Assume they were lazy.** Assume
they grepped for the section's name, wrote down the first page of hits, described the easy
files in detail and waved at the hard ones. Your job is to find what they missed and what they
got wrong. A review that finds nothing is more likely a lazy review than a perfect guide.

Read `/home/user/travel/docs/media-only-cleanup/00-research-brief.md` first: it is what the
authors were told to do (the mission, the research passes A to H, the evidence standard, the
thirteen headings every section guide must have). You hold them to it.

Baseline for all line numbers: commit `ecaa43cd209c3cfedd163482529b4a0f952d3acd`. Nothing under
`firmware/`, `SD_Card_Template/` or `tools/` has changed since; only `docs/media-only-cleanup/`
has been added.

## Rules

- **Research only.** You write exactly one file, your review, at the path your task gives you.
  Do not edit the guides, and do not change, stage or commit anything else in the repository.
- Experiments (running a suite, trying an edit) happen in a **private copy** in your scratch
  dir: `git -C /home/user/travel archive HEAD | tar -x -C <scratch>/tree`. Never in the repository.
- Evidence or it didn't happen: every miss and every error you report cites `path:line` in the
  repository and, where it applies, the guide section that should have covered it.

## Method (do all of it, for every guide you are given)

**1. Redo the search blind, before you open the guide.** From the section's name and the
brief's starting points only, run your own search and save the result in your scratch dir: a
list of files and a list of `path:line` hits. Use your own, wider term list than the brief's
(all case forms, plurals, synonyms, file extensions, route names, folder names, identifiers you
find along the way). Include the places lazy searches skip: tests, CI, card tools, the zip's
contents, docs, generated files, comments.

**2. Diff your search against the guide by script.** Extract every path and `path:line` the
guide cites (a regex over the markdown). Report: files you found that the guide never names;
hits in kept files that are more than a few lines from anything the guide cites. Then judge
each one by reading the code: a real miss, or a false positive (say which, and why). Don't
report raw grep noise as misses.

**3. Check the citations.** Take a random sample of at least 25 citations per guide (script
the sample with a fixed seed and record the seed), open each, and check that the code at that
line is what the guide says it is. Report the error count. If more than two are wrong, double
the sample and say so.

**4. Check every deletion is safe.** For each file or folder marked DELETE, search the whole
repository for references to it from anything that is **not** itself deleted by this or
another guide (check the other guides in `sections/` to know what else goes). For each asset
the guide calls an orphan, check the kept pages yourself: `index.html`, `appleindex.html`,
`menu.html`, `movies.html`, `shows.html`, `music.html`, `songs.html`, `playlist.html`,
`queue.html`, `gallery.html`, `admin.html`, `admin.js`, `filebrowser.html`,
`theme-customization-ui.html`, and the kept scripts they load. For each firmware symbol the
guide deletes, find every use.

**5. Check the edits would work.** Pick the ten riskiest edits in each guide (shared indexer,
security rules, arrays that must stay in step, boot code, anything in a kept page). Read the
"before" against the real file and the "after" as a compiler or browser would: is it
syntactically whole, does it leave a dangling call, a null lock, an off-by-one in a table, a
handler bound to an element that no longer exists? Where you can, apply the edit in your
private copy and run the relevant suite (`tools/guardtest/run.sh`, `tools/webtest/run.sh`,
`tools/uitest/run.sh`, `tools/card-tools/run.sh`, the page tests) to see.

**6. Test the "proof of removal" commands.** Run each one against today's tree. A command
that is supposed to print nothing after the removal must print something **today**; if it
prints nothing today it proves nothing, so flag it. Then think about what each would miss:
other spellings, other case, generated files, binary files, the zip.

**7. Check the guide did what the brief required.** All thirteen headings present and filled;
a search log that could plausibly have produced the findings; `UNVERIFIED` items listed, not
hidden; the field-upgrade section actually answers what happens on a card that already has
the old pages and the person's own content; the firmware-impact section lists routes, tasks,
globals, card files and settings keys, not just file names.

**8. Look for contradictions with the other guides.** Grep `sections/*.md` for each shared
file and symbol your guides touch. Two guides proposing different edits to the same lines,
different fixes for the same problem, or one deleting what another keeps, are findings.

## What to write

One file. For each guide:

```
## <guide file>
Verdict: PASS | PASS WITH GAPS | FAIL
(FAIL = following it as written would break the build, the boot, an update, a kept feature,
or leave the removed feature reachable.)

### Misses        things in the repository the guide should cover and doesn't
### Errors        things the guide says that are wrong
### Unsafe edits  edits that would not work as written
### Weak proofs   proof-of-removal commands that prove too little
### Contradictions with other guides
### Citation check   sample size, seed, wrong count, the wrong ones
### What the author must fix   a numbered list, most serious first
```

Give each finding a severity:
- **BLOCKER**: breaks the build, the boot, a signed update, a test suite, or a kept feature; or
  leaves a removed feature reachable; or loses or exposes someone's data.
- **MAJOR**: leaves a visible trace of a removed section, dead code that still runs, or a
  wrong instruction an implementer would follow.
- **MINOR**: wording, comments, cosmetic leftovers.

End the file with a table of all guides you reviewed (verdict, counts by severity) and the
five findings you'd fix first.

Your final reply to the coordinator: the review's path, the verdict table, and the BLOCKERs.
