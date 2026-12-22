# Feature patches on this branch

This branch bundles several independently useful patches on top of
`release/2.1.0`, each as its own self-contained commit. Build from the tip
of this branch to get all of them, or cherry-pick just the commit(s) you
want onto your own base.

Current patches, oldest first:

- `b9ca7ba3` feat: sort clippings by book position instead of arrival order
- `7991543c` feat: add exact page count and local stable page number status bar items

(`269093f4`, Windows build notes, is not a toggleable feature: general
development notes, safe to keep regardless of which patches above you take.)

## Taking just one

```
git checkout release/2.1.0
git cherry-pick <hash>
```

## Taking several

Cherry-pick each hash you want, in the order they appear on this branch
(oldest first). Each patch only touches files specific to its own feature,
with one exception, see below.

## The one shared file: CHANGELOG.md

Every patch above adds its own bullet under a `## [Unreleased]` heading. The
first patch creates that heading; later ones assume it is already there. If
you cherry-pick a later commit without the earlier one(s), Git will likely
stop on a small conflict in `CHANGELOG.md`: resolve it by keeping only the
new bullet from the commit you are applying, under its own `## [Unreleased]`
section, and drop whatever it expected to already be there. No other file
is touched by more than one of these commits as of this writing.

## Keeping this list current

Whenever a new independent patch is added to this branch, add its hash and
one-line description to the list above.
