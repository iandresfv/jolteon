# ADR-0005 — Field values are a `std::variant`; unknown data is preserved

- **Status:** Accepted
- **Date:** 2026-12-11

## Context

A field in a FIT message can be a signed or unsigned integer of one to eight bytes, a 32-bit or
64-bit float, a string, raw bytes, or an array of any of the numeric types. Each base type also
reserves one bit pattern that means "no value here": a heart rate of `0xFF` is not 255 beats per
minute, it is a sample without heart rate.

Separately, a watch writes more than the public profile documents. An activity file from a
current device contains message numbers that appear in no published table.

## Decision

- **A field value is a closed set of alternatives, as a `std::variant`**: absent, a signed
  integer, an unsigned integer, a floating-point number, a string, raw bytes, an array.
- **Behaviour over a value is a visitor `struct`** with one `operator()` per alternative,
  applied with `std::visit`. Adding an alternative makes every visitor that misses it fail to
  compile.
- **The invalid marker becomes "absent" at the moment of decoding.** No magic number leaves the
  decoder, and nothing downstream compares against `0xFF`.
- **In the activity model, a missing measurement is an empty `std::optional`**, never a zero.
- **The decoder keeps every message and every field**, whether or not the tables know its
  number. An unknown message comes out with its number and its values; `dump` prints it.
- **Names never change decoding.** Adding a row to the tables changes how a value is labelled
  and scaled, not which bytes are read.

## Consequences

- An average over heart rate cannot be dragged down by a sensor dropout that became a zero.
- Undocumented data survives and can be examined later without decoding the files again
  differently.
- Every consumer of a value has to say what it does with each alternative, including "absent".
  That is the intent.
- Decoded messages hold values the program does not use yet, which costs memory. Activity files
  are small enough for that not to matter.

## Reversal

Dropping unknown messages is a filter after decoding, not a change to the decoder.
