# Changelog
All notable changes to this project are documented here. Format: [Keep a Changelog 1.1](https://keepachangelog.com/en/1.1.0/); versioning: [SemVer](https://semver.org/).

## [Unreleased]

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
