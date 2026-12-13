# ADR-0013 — Commands are a tested library

- **Status:** Accepted. Supersedes the parts of [ADR-0002](0002-pure-core-io-at-the-edges.md)
  and [ADR-0010](0010-repository-shape.md) that describe `apps/jolteon` as a composition root
  with no logic worth a test.
- **Date:** 2026-12-13

## Context

ADR-0002 and ADR-0010 expected the command line to parse arguments, call the modules and print,
with nothing in it worth a unit test. The commands turned out to hold behaviour a user sees:
table layout, what is printed when a value is absent, rounding, the wording of every error, the
exit code, and the rule that the API key is never printed. Mistakes there are only caught by a
test, and some were: a small descent printed as "-0 m", and a split distance of zero reaching the
argument parser's generic message instead of a clear one.

## Decision

- **Each command is a function** in `apps/jolteon/cli/`, built as the `jolteon_cli` library. It
  receives its parsed options and the output and error streams (`std::ostream &`), and returns
  the exit code: 0 for success, 1 for a failure while running, 2 for a usage error.
- **`main.cpp` stays a composition root.** It declares the command line with CLI11, builds the
  adapters (the curl client, the real pause between downloads, the key from the environment),
  calls one command function, and catches what escapes as a start-up failure (ADR-0004).
- **Commands are tested** in `tests/cli/` against synthetic activities and the scripted HTTP
  fake, by comparing what they print and return.
- **Logic about the data still belongs to a module.** Reading an activity file lives in
  `library`, where `sync` uses it too; a command only chooses what to show and how.

## Consequences

- What a user reads is under test, error messages included.
- `jolteon_cli` links every module, so the dependency rule of ADR-0010 holds for the modules and
  stops at the command line. No module links `jolteon_cli`.
- `main.cpp` itself has no unit test. Its option declarations are checked by running the
  program, and the README transcripts are produced by it.

## Reversal

A command function can be folded back into `main.cpp` by moving its body; nothing but `main.cpp`
depends on `jolteon_cli`.
