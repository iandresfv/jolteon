# ADR-0002 — A pure core, I/O at the edges, one port

- **Status:** Accepted; the bullet about the command line is superseded by [ADR-0013](0013-commands-are-a-tested-library.md)
- **Date:** 2026-12-11

## Context

The program does three kinds of work: it interprets bytes, it computes numbers from the result,
and it moves files around (from disk, from a web service). The first two are where the rules
are, and where a mistake silently produces a wrong number. The third is where everything slow
and unreliable is.

If the three are mixed, testing a rule of the format needs a file on disk, and testing the sync
needs a network.

## Decision

**The core is pure.** Five modules take bytes and values and return values:

| Module | In | Out |
|---|---|---|
| `support` | bytes, numbers | integers read with bounds checks, checksums, conversions |
| `fit` | a span of bytes | messages, or an error with its offset |
| `profile` | a message and field number | a name, a scale, a unit |
| `activity` | messages | a typed activity |
| `metrics` | an activity and athlete values | numbers |

They include only standard headers. They open no file and no socket, start no thread, and never
read a clock or an environment variable. A check in CI searches them for third-party includes.

**I/O lives in two modules at the edge.** `library` reads and writes activity files.
`garmin` talks to the web service.

**One port.** The network is reached through `HttpClient`, an abstract base class with a
libcurl adapter. Tests replace it with a scripted fake. The pause between downloads comes from
an injected function, so no test sleeps.

**What is deliberately not a port:**

- The decoder's input. A span of bytes is already the narrowest interface there is.
- The filesystem. `library` uses `std::filesystem` directly and is tested in a temporary
  directory; an abstraction over it would be tested by the same temporary directory.
- The command line. `apps/jolteon` is a composition root with no logic worth a test.

## Consequences

- Every rule of the format and every metric is tested with data the test builds in memory, and
  the tests run in milliseconds.
- The fuzzer can call the decoder directly.
- The whole file is read into memory before decoding. Activity files are small; this would be
  the wrong choice for a format with gigabyte files.
- The core cannot log. What it has to say, it returns.

## Reversal

Giving the decoder a streaming interface later would add a function beside the existing one; the
span-based function would remain as the simple case.
