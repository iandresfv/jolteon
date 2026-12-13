# Changelog
All notable changes to this project are documented here. Format: [Keep a Changelog 1.1](https://keepachangelog.com/en/1.1.0/); versioning: [SemVer](https://semver.org/).

## [Unreleased]

## [0.5.1] - 2026-12-13

### Fixed
- `jolteon sync` now stops at the first refused download (403) or server error (5xx), as it
  already did for a refused key and for too many requests, instead of trying the remaining
  activities. A download the service does not have (404) is still reported and skipped.

## [0.5.0] - 2026-12-13

### Added
- `jolteon sync` fetches new activities from the Garmin Connect Personal API into a local
  folder (`--dir`, default `data/activities`), stored as `<year>/<start>Z_<id>.fit`. It is
  incremental: it reads the list newest first and stops at the first page with nothing new
  (`--full` walks the whole list), so a second run downloads nothing. It downloads at most
  `--limit` new files (default 20), one at a time with a one-second pause, checks that each
  download decodes before storing it, and writes each file atomically. `--since DATE` limits the
  list to activities from that date on. The API key comes from `GARMIN_PERSONAL_API_KEY` or from
  the file named by `--key-file`, never from the command line.
- `make dev-shell` passes `.env` to the container when the file exists.

## [0.4.0] - 2026-12-13

### Added
- Training metrics computed from the recorded samples, with pauses left out: totals, elevation
  gain, splits, time in heart rate zones, best efforts, peak averages, aerobic decoupling and
  training load. Every definition, threshold and default is written down in
  [`docs/metrics.md`](docs/metrics.md).
- `jolteon summary FILE` prints the computed totals next to the watch's own: distance, active
  time, elapsed time, pace, average and maximum heart rate, and ascent, plus aerobic decoupling
  and training load. `jolteon zones FILE` prints the active time spent in each heart rate zone.
- `jolteon splits FILE` prints one row per split of equal distance (`--every`, default 1000 m)
  with its time, pace, heart rate and climb. `jolteon best FILE` prints the fastest time over
  400 m, 1 km, 1 mile, 5 km, 10 km, half marathon and marathon, and the highest average heart
  rate and power over 1, 5 and 20 minutes.
- `jolteon log FOLDER` reads every FIT file under a folder and prints a weekly training log:
  per ISO week on the watch's local calendar, the number of activities, distance, active time
  and load, the last 12 weeks by default (`--weeks`). It ends with the 7-day and 28-day load as
  of the last activity and their ratio. Files that cannot be read are reported and skipped, and
  the same activity found twice is counted once.
- Athlete values for zones, load and the log come from `--max-hr`, `--rest-hr` and `--sex`, or
  from a file of `key = value` lines given with `--athlete` (default `data/athlete.conf`);
  flags win over the file.

### Fixed
- The synthetic example activity ends at exactly 5 km instead of 0.63 m past it.

## [0.3.0] - 2026-12-13

### Added
- Typed activities built from a file: samples in physical units, laps and sessions as the watch
  recorded them, pauses from timer events, beat-to-beat intervals, the device, and a count of
  every message.
- `jolteon info FILE` prints the device, sport, start, sample coverage, the watch's totals and
  the message counts; `jolteon laps FILE` prints one row per lap; `jolteon records FILE` prints
  one row per sample, as a table or with `--format csv`.
- `examples/morning-run.fit`, a synthetic 5 km run on made-up coordinates with five laps and a
  pause, generated from a fixed seed by `make example`.
- `make reference-check` compares the decoder's output with Garmin's reference decoder over a
  folder of files; CI runs it over the fixtures.

### Changed
- `jolteon dump` prints message and field names, values in physical units (metres, seconds,
  degrees, UTC times) and enumeration names. `--raw` keeps the numeric output. Device serial
  numbers are printed as `hidden` unless `--show-serial` is given, in every output format.

### Fixed
- Text fields that hold bytes which are not valid UTF-8, such as leftovers after the terminator
  of a fixed-size string, are printed with those bytes as `\xNN` escapes, so the output is
  always valid UTF-8. The decoded value keeps every byte.

## [0.2.0] - 2026-12-13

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
- Six synthetic FIT files under `tests/fixtures/`, generated by code, and a fuzz target for the
  decoder (`make fuzz`) seeded with them.
- `make coverage` prints the line coverage of the sources, and `make check` now also verifies
  that the decoder and the other core modules include nothing but the standard library.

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

[Unreleased]: https://github.com/iandresfv/jolteon/compare/v0.5.1...HEAD
[0.5.1]: https://github.com/iandresfv/jolteon/compare/v0.5.0...v0.5.1
[0.5.0]: https://github.com/iandresfv/jolteon/compare/v0.4.0...v0.5.0
[0.4.0]: https://github.com/iandresfv/jolteon/compare/v0.3.0...v0.4.0
[0.3.0]: https://github.com/iandresfv/jolteon/compare/v0.2.0...v0.3.0
[0.2.0]: https://github.com/iandresfv/jolteon/compare/v0.1.0...v0.2.0
[0.1.0]: https://github.com/iandresfv/jolteon/releases/tag/v0.1.0
