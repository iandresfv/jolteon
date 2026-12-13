# Architecture Decision Records

Each file records one decision: the context it was made in, the options that were weighed, what
was chosen, what that costs, and how to undo it.

Records are immutable once accepted. A decision that changes gets a new record that supersedes
the old one; the old file stays, with its status updated, so the history of the system's
reasoning survives.

Format follows [Michael Nygard's template](https://cognitect.com/blog/2011/11/15/documenting-architecture-decisions).
Facts marked "checked 2026-12-11" were read from package indexes, compiler output and published
sources on that date.

## Language and structure

| # | Decision | Status |
|---|---|---|
| [0001](0001-cpp23-language-baseline.md) | C++23 as the language baseline | Accepted |
| [0002](0002-pure-core-io-at-the-edges.md) | A pure core, I/O at the edges, one port | Accepted; partly superseded by 0013 |
| [0004](0004-expected-failures-are-values.md) | Expected failures are values | Accepted |
| [0010](0010-repository-shape.md) | Repository shape | Accepted; partly superseded by 0013 |
| [0013](0013-commands-are-a-tested-library.md) | Commands are a tested library | Accepted |

## Data

| # | Decision | Status |
|---|---|---|
| [0003](0003-fit-decoder-from-the-byte-level.md) | The FIT decoder is written from the byte level and checked against a reference | Accepted |
| [0005](0005-field-values-as-variants.md) | Field values are a `std::variant`; unknown data is preserved | Accepted |
| [0006](0006-files-are-the-source-of-truth.md) | Files are the source of truth; sync is incremental and idempotent | Accepted |
| [0009](0009-personal-data-stays-out.md) | Personal data never enters the repository | Accepted |
| [0012](0012-metrics-as-pure-functions.md) | Metrics are pure functions with written definitions | Accepted |

## Build, quality and process

| # | Decision | Status |
|---|---|---|
| [0007](0007-cmake-presets-and-toolchain-image.md) | CMake presets and distribution packages in one toolchain image | Accepted |
| [0008](0008-quality-gates.md) | Quality gates | Accepted |
| [0011](0011-versioning-releases-and-history.md) | Versioning, releases, changelog and history | Accepted |
