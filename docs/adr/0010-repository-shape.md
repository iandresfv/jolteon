# ADR-0010 — Repository shape

- **Status:** Accepted; the role of `apps/jolteon` is superseded by [ADR-0013](0013-commands-are-a-tested-library.md)
- **Date:** 2026-12-11

## Context

A decoder, a model, a set of metrics, a sync client and a command line could be several
repositories or several programs. They are released together, tested together, and share one
toolchain.

## Decision

One repository, one program.

```
src/jolteon/<module>/   one static library per module; headers and sources side by side
apps/jolteon/           the composition root
tests/                   unit tests mirroring src/jolteon/, the FIT builder, fixtures
examples/                one synthetic activity
fuzz/                    the decoder's fuzz target and its seed corpus
tools/                   the script that asks the reference decoder for a dump
docker/                  the toolchain image
docs/adr/                these records
```

Dependency directions are fixed and enforced by what each CMake target links:

```
fit → support                     metrics → activity
activity → fit, profile, support  library → fit, activity
garmin → support, library         support, profile → nothing
```

- `apps/jolteon` parses arguments, constructs adapters, calls the modules and prints. It holds
  no logic worth a unit test; anything that is moves into a module.
- The metrics do not link the decoder. They see an activity, not a file.
- The sync does not link the metrics. It moves files.
- One program with subcommands, not one program per task: the tasks share the same reading and
  printing code, and one binary is one thing to version.
- One version for the whole repository, defined in the root `CMakeLists.txt`.

## Consequences

- A change that spans the decoder, the model and a command is one commit and one gate.
- The decoder can be extracted later at no cost: it already depends only on `support`.
- A module's public headers are everything in its directory; there is no separate `include/`
  tree to keep in step.

## Reversal

A module with no inbound edges from the others can be moved to its own repository with its
tests; the dependency rule above is what keeps that true.
