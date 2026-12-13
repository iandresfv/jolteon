# Changelog
All notable changes to this project are documented here. Format: [Keep a Changelog 1.1](https://keepachangelog.com/en/1.1.0/); versioning: [SemVer](https://semver.org/).

## [Unreleased]

### Added
- A FIT file decoder written from the byte level: file headers, definition and data messages
  in both byte orders, every base type with its invalid value, arrays and strings, compressed
  timestamps, developer fields kept as raw bytes, chained files, and the header and file CRCs.
  Messages the program does not know are kept and printed by number. A malformed file is
  reported with a named error and the byte offset where it stops making sense.
- `jolteon check FILE...` reports whether each file decodes, or its error and offset, and exits
  with 1 if any file fails.
- `jolteon dump FILE` prints every message and field; `--message N` and `--limit N` narrow it,
  and `--canonical` prints one stable line per message for comparison with other decoders.

## [0.1.0] - 2026-12-13

### Added
- A reproducible toolchain image (Ubuntu 26.04 with GCC 15 and Clang 21) and CMake presets for
  debug, release, sanitizer and static-analysis builds, driven through `make`.
- `make check`, the gate every change passes: formatting, a build with warnings as errors,
  clang-tidy, the tests, and the tests again under the address and undefined-behaviour
  sanitizers. `make docker-check` runs it on a machine that only has Docker.
- Git hooks that check the commit subject and refuse to stage an activity file outside the
  fixture and example folders.
- `jolteon --version` and `jolteon --help`.
- Continuous integration on every pull request and every push to `main`: formatting and static
  analysis, builds and tests with GCC and Clang in debug and release, the sanitizer test run,
  Conventional Commit subjects, a changelog entry, and a check that no activity file or secret
  is tracked. Every job runs inside the same toolchain image as local development.
- Tagged versions publish their changelog section as a GitHub Release.

[Unreleased]: https://github.com/iandresfv/jolteon/compare/v0.1.0...HEAD
[0.1.0]: https://github.com/iandresfv/jolteon/releases/tag/v0.1.0
