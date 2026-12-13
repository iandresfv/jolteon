# ADR-0008 — Quality gates

- **Status:** Accepted
- **Date:** 2026-12-11

## Context

C++ lets a program be wrong in ways that do not show until much later: an ignored return value,
a narrowing conversion, a read past a buffer. A decoder for a binary format is where those live.
Review alone does not catch them reliably. Tools do, if they run on every change and their
findings are fatal.

## Decision

`make check` is the single gate. A change is done when it passes, locally and in CI, and CI runs
the same command in the same image (ADR-0007).

| Gate | Tool | Policy |
|---|---|---|
| Formatting | clang-format | Checked, never discussed |
| Warnings | GCC and Clang, `-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow` and more | Errors, on both compilers |
| Static analysis | clang-tidy (`bugprone`, `cert`, `cppcoreguidelines`, `modernize`, `performance`, `readability`, …) | Findings are errors; a suppression names its check |
| Unit tests | GoogleTest | Inputs are built in the test; expected values are stated in the test |
| Memory and undefined behaviour | AddressSanitizer + UndefinedBehaviorSanitizer | The whole test suite runs under them on every change |
| Agreement with a reference | The canonical dump compared with the reference decoder's | Every fixture, on every change |
| Hostile input | libFuzzer | The decoder, under the sanitizers |
| Core purity | A search in CI | No third-party include in the core modules |
| Personal data | A search in CI and a local hook | No activity file outside the fixture and example folders |
| Commit subjects | A check in CI | Conventional Commits |
| Changelog | A check in CI | Touched, or the pull request says why not |

Coverage is measured and reported, not gated: a threshold invites tests written for the number.
Valgrind is available as `make memcheck` for a second opinion.

Every commit on `main` must pass the gate on its own, so history can be bisected.

## Consequences

- The gate takes minutes, not seconds. That is the price of two compilers and a sanitizer run.
- Some clang-tidy checks disagree with the house style and are disabled, each with its reason
  in the commit that disables it.
- Third-party headers are excluded from warnings and analysis.

## Reversal

Each row is independent: removing one is deleting a Makefile line and a CI job.
