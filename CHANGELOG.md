# Changelog
All notable changes to this project are documented here. Format: [Keep a Changelog 1.1](https://keepachangelog.com/en/1.1.0/); versioning: [SemVer](https://semver.org/).

## [Unreleased]

### Added
- Continuous integration on every pull request and every push to `main`: formatting and static
  analysis, builds and tests with GCC and Clang in debug and release, the sanitizer test run,
  Conventional Commit subjects, a changelog entry, and a check that no activity file or secret
  is tracked. Every job runs inside the same toolchain image as local development.
