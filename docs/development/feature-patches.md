# Feature patches on this branch

This branch bundles several independently useful patches on top of
`release/2.1.0`, each as its own self-contained commit. Build from the tip
of this branch to get all of them, or cherry-pick just the commit(s) you
want onto your own base.

Current patches, oldest first:

- `b9ca7ba3` feat: sort clippings by book position instead of arrival order
- `7991543c` feat: add exact page count and local stable page number status bar items
- Full-text search in the EPUB reader (Search Book), four commits taken
  together, in order, see "Search Book: take all four" below:
  - `90e2c515` feat: add full-text search to the EPUB reader
  - `adf3f44b` fix(search): make the result highlight survive grayscale text passes
  - `8ec7bac0` fix(search): resolve hits split by a line-wrap hyphen
  - `cdcb1d35` fix(search): treat non-breaking spaces as word separators

(`269093f4`, Windows build notes, is not a toggleable feature: general
development notes, safe to keep regardless of which patches above you take.)

## Taking just one

```
git checkout release/2.1.0
git cherry-pick <hash>
```

This works as-is for `b9ca7ba3` and `7991543c`, each a single self-contained
commit. Search Book is not: see the next section.

## Search Book: take all four

Unlike the other two patches, the four Search Book commits are not
independent of each other: each of the three `fix(search)` commits patches
code the previous one(s) already introduced, so they only cherry-pick
cleanly, and only produce working search, in the order listed above,
starting from `90e2c515`. Taking a later one without the earlier ones will
fail outright (the code it patches is not there yet) or silently leave a
known bug in place.

```
git checkout release/2.1.0
git cherry-pick 90e2c515 adf3f44b 8ec7bac0 cdcb1d35
```

## Taking several patches

Cherry-pick each hash (or, for Search Book, the whole ordered group of four)
you want, in the order they appear on this branch (oldest first). Across
*different* patches (sort clippings, exact page count, Search Book), only
one file is shared, see below; Search Book's own four commits naturally
touch each other's files, that is expected and not a conflict to watch for.

## The one shared file: CHANGELOG.md

Every patch above adds its own bullet under a `## [Unreleased]` heading
(for Search Book, only its first commit, `90e2c515`, touches `CHANGELOG.md`;
the three fixes on top of it do not add their own bullet). The first patch
you take creates that heading; later ones assume it is already there. If you
cherry-pick a later patch without an earlier one, Git will likely stop on a
small conflict in `CHANGELOG.md`: resolve it by keeping only the new bullet
from the commit you are applying, under its own `## [Unreleased]` section,
and drop whatever it expected to already be there. No other file is shared
across *different* patches as of this writing.

## Keeping this list current

Whenever a new independent patch is added to this branch, add its hash and
one-line description to the list above. Whenever a new `fix(...)` commit is
added on top of an existing grouped patch like Search Book, add its hash to
that patch's own ordered list instead of as a new top-level entry.
