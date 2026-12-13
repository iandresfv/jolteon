# ADR-0001 — C++23 as the language baseline

- **Status:** Accepted
- **Date:** 2026-12-11

## Context

The codebase starts today. There is no installed base and no old compiler to keep working, so
the standard can be chosen for what it gives the design:

- `std::expected` makes "this can fail, and here is why" part of a function's type (ADR-0004).
- `std::print` and `std::format` give one type-safe formatting model.
- Ranges, `std::ranges::to` and views replace most hand-written loops in the metrics.
- `std::span`, `std::byte`, `std::byteswap` and `std::endian` cover the byte-level work of the
  decoder without pointer arithmetic.
- `std::variant`, `std::optional` and `std::unique_ptr` (older, but central here) carry field
  values, missing sensors and the ownership model (ADR-0002, ADR-0005).

Compilers available in the reference image, checked 2026-12-11: GCC 15.2 and Clang 21.1 on
Ubuntu 26.04.

## Decision

- `-std=c++23`, compiler extensions off.
- GCC 15 and Clang 21 are the reference compilers. A language or library feature is used only
  if both implement it.
- No C++26 features, even where one compiler already offers them.
- No modules. Headers and sources, with `#pragma once`.

## Consequences

- The code does not build with compilers older than GCC 14 or the Clang releases of the same
  period, which lack `<print>`. Enterprise distributions one generation back cannot build it
  without a newer toolchain.
- Modules are left out because build-system and tooling support is still uneven across
  compilers; revisiting it is a separate decision.
- Contributors need the reference image or an equally recent compiler; the image is one command
  away (ADR-0007).

## Reversal

Dropping to C++20 means replacing `std::expected` with a third-party equivalent and `std::print`
with `{fmt}`. Both are mechanical, and both add a dependency to a core that today has none.
