# ADR-0003 — The FIT decoder is written from the byte level and checked against a reference

- **Status:** Accepted
- **Date:** 2026-12-11

## Context

FIT is the binary format sports watches and bike computers write. A file is a header, a
sequence of records and a checksum. The records describe themselves: a definition message
declares a layout (byte order, message number, and for each field its number, size and base
type), and the data messages that follow are those fields, packed. Seventeen base types, two
byte orders, an optional compressed header that carries a five-bit time offset.

Garmin publishes SDKs for it in several languages. Their licence does not allow redistributing
the SDK, or derivatives of it, under terms that let others modify them; this repository is MIT.
Independent open-source decoders exist in other languages.

Apart from the licence, this program exists to work at the byte level: fixed-width integers,
byte order, bit masks, sizes taken from untrusted input. Linking a library that does all of that
would leave little to build.

## Decision

- **Write the decoder**, from the public description of the protocol, for the whole file
  structure: both header sizes, definitions and redefinitions, every base type, arrays and
  strings, invalid-value markers, compressed timestamps, developer field bytes, the header and
  file checksums, chained files.
- **No file from the SDK is in this repository**: no source, no profile spreadsheet, no example
  file, no tool.
- **Correctness comes from a reference, not from confidence.** The same synthetic files are
  decoded by Garmin's own decoder, installed as an external tool in the toolchain image, and the
  two outputs are compared field by field through a canonical text dump.
- **The file is untrusted input.** Every read is bounds-checked; every size taken from the file
  is compared with the bytes that remain before it is used; the decoder is fuzzed under the
  sanitizers.
- **Malformed input is a value** (ADR-0004) carrying the byte offset and the reason.
- **Names are a separate, small table.** The decoder knows structure; which message number is a
  lap and which field is heart rate lives in `profile`, for the messages an activity uses.

## Consequences

- This is not a general-purpose FIT library. It names the messages of an activity file and
  keeps the rest by number (ADR-0005).
- Profile-level expansions (subfields, components, accumulated fields) are not implemented at
  first; where the reference decoder would expand a field, the comparison is made on raw values.
- The reference decoder does not accept compressed timestamp headers, so that rule is covered
  only by this repository's own tests.
- The comparison depends on a Python package, in the toolchain image only.

## Reversal

Replacing the implementation with a library would keep `profile`, `activity`, `metrics` and the
command line, and delete `fit` behind the same `decode` function.
