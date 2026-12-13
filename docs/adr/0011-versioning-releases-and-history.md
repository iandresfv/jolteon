# ADR-0011 — Versioning, releases, changelog and history

- **Status:** Accepted
- **Date:** 2026-12-11

## When a version is cut

At each milestone. A `0.y.0` minor for every milestone that adds a capability; a `0.y.z` patch
only for a fix worth tagging on its own.

`v1.0.0` means the command-line interface and the canonical dump format are declared stable.
After 1.0 those two are the public surface that SemVer protects.

The version has one source: `project(... VERSION x.y.z)` in the root `CMakeLists.txt`. The
program reports it with `--version`.

## History

- **Commits are [Conventional Commits](https://www.conventionalcommits.org)**, one logical
  change each, and each passes the gate on its own.
- **A milestone is one branch and one pull request**, made of a series of such commits.
- **Pull requests are merged by rebase.** Every commit lands on `main` unchanged, history is
  linear, and `git bisect` lands on a small, green change.

Rejected: squash merging, which would collapse a milestone's eight or so logical changes into
one commit and take the reasoning out of the history. Also rejected: one pull request per
commit, which multiplies review and CI round trips without changing what lands on `main`.

`main` is protected: pull request required, required checks, linear history, no force-push.

## Changelog and releases

Hybrid, deliberately.

- `CHANGELOG.md` follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and is written
  by hand: each behaviour-changing commit adds a bullet under `[Unreleased]`, in prose for a
  reader of the release page.
- The milestone's last commit, `chore(release): prepare vX.Y.Z`, renames `[Unreleased]` to a
  dated section and bumps the version.
- After the merge, an annotated `vX.Y.Z` tag is pushed from `main`. A workflow checks that the
  tag has a CHANGELOG section and publishes it as the GitHub Release.

Rejected: generating the changelog from commit subjects. It yields one-line engineering entries
where a reader wants to know what the program can do now.

## Consequences

- Rebase merging means the commits on `main` have different hashes from those on the branch,
  and every commit of a pull request must be clean, not only the last one.
- Releasing is three manual steps (release commit, merge, tag). At this cadence that is cheaper
  than maintaining release automation.

## Reversal

Changing the merge method is a repository setting. The changelog and tag conventions do not
depend on it.
