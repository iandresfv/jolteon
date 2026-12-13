# ADR-0004 — Expected failures are values

- **Status:** Accepted
- **Date:** 2026-12-11

## Context

Most of what goes wrong in this program is ordinary: a file is truncated because the watch lost
power, a checksum does not match, an activity has no heart rate strap data, the web service
answers 429, a download is not a ZIP. A caller can and should do something about each of them:
print the offset, skip the file, stop the sync and keep what was written.

C++ offers three ways to report a failure: a `bool`, an exception, and since C++23
`std::expected`.

## Decision

- **A failure a caller can handle is returned** as `std::expected<T, E>`. `E` is a small type
  that says what happened and where: `DecodeError` (code and byte offset), `BuildError`,
  `HttpError`, `ZipError`, `IoError`.
- **Every such function is `[[nodiscard]]`**, and the result is never read with `.value()`
  before it is checked.
- **Error kinds are `enum class`**, so a `switch` over them is checked by the compiler.
- **Exceptions are for what nobody can handle locally**: a programming error, memory
  exhaustion, a failure at start-up. They are caught once, in `main`, and reported as a message
  and a non-zero exit code.
- **A missing value is not a failure.** A sample without heart rate holds an empty
  `std::optional` (ADR-0005).

## Consequences

- A function's signature says whether it can fail and how.
- Error paths are tested like any other return value, without `EXPECT_THROW`.
- Call sites carry more code than with exceptions. The monadic operations of `std::expected`
  keep the common chains short.
- Third-party libraries that throw are wrapped at the adapter, which converts to a value.

## Reversal

A function can be changed from returning `std::expected` to throwing one at a time; the
compiler lists every caller that still inspects the result.
