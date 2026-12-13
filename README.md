# jolteon

A training-data tool in modern C++23. It decodes the activity files a sports watch writes, byte
by byte, turns them into typed activities, and computes training metrics from the recorded
samples: splits, time in heart rate zones, best efforts, training load.

> **Work in progress.** The [status table](#status) says what exists today. The rest of this
> page describes the design the milestones implement.

## Contents

- [Why](#why)
- [Status](#status)
- [Try it](#try-it)
- [Architecture](#architecture)
- [Commands](#commands)
- [Metrics](#metrics)
- [Design choices](#design-choices)
- [Tech stack](#tech-stack)
- [Building and testing](#building-and-testing)
- [Engineering practices](#engineering-practices)
- [Privacy](#privacy)
- [Scope and limits](#scope-and-limits)
- [License](#license)

## Why

A sports watch records a sample every second: position, heart rate, cadence, altitude. At the
end of a run it writes them into one compact binary file, in a format called FIT. Most software
shows that file as a finished dashboard. This project opens it:

- **a decoder** that reads the format from the byte level and reports exactly where a damaged
  file stops making sense;
- **a model** that turns the decoded messages into an activity with samples, laps and pauses;
- **metrics** computed from the samples by small pure functions, each with a written definition;
- **a sync** that keeps a local folder up to date with the activities of one's own account.

The file is treated as what it is: input written by a small device, possibly truncated, possibly
corrupt. Nothing in it is trusted before it is checked, and nothing in it is thrown away.

## Status

| Milestone | Delivers | Version | State |
|---|---|---|---|
| M0 — Foundation | Toolchain image, build presets, formatter, static analysis, sanitizers, tests, CI | `v0.1.0` | Done |
| M1 — FIT decoder | Headers, definitions, every base type, both byte orders, compressed timestamps, CRC checks; `check` and `dump` | `v0.2.0` | Done |
| M2 — Activities | Typed activities with samples, laps and pauses; `info`, `laps`, `records`; decoder compared with a reference implementation | `v0.3.0` | Planned |
| M3 — Training metrics | Splits, zones, best efforts, decoupling, load, weekly log; `summary`, `splits`, `zones`, `best`, `log` | `v0.4.0` | Planned |
| M4 — Garmin sync | `sync`: new activities from the Garmin Connect Personal API into a local folder | `v0.5.0` | Planned |

## Try it

Inside the toolchain image (`make dev-image`, `make dev-shell`, then `make build` and
`alias jolteon=./build/dev/apps/jolteon/jolteon`), on a synthetic file from `tests/fixtures/`:

```console
$ jolteon check tests/fixtures/minimal.fit
tests/fixtures/minimal.fit: valid, 1 file, 6 messages

$ head -c 100 tests/fixtures/minimal.fit > build/truncated.fit
$ jolteon check build/truncated.fit
build/truncated.fit: truncated_data at byte 100: the input ends before the data section and file CRC the header declares

$ jolteon dump tests/fixtures/minimal.fit --limit 3
file 1: header_size=14 protocol=2.0 profile=21.223 data_size=169 messages=6
message 0 local=0 offset=35
    0 enum    = 4
    1 uint16  = 255
    2 uint16  = 1
    3 uint32z = 12345
    4 uint32  = 1100000000
message 21 local=1 offset=64
  253 uint32  = 1100000000
    0 enum    = 0
    1 enum    = 0
message 20 local=2 offset=98
  253 uint32  = 1100000000
    0 sint32  = 11930465
    1 sint32  = -357913941
    3 uint8   = 120
    5 uint32  = 0
   73 uint32  = 3000
   78 uint32  = 2600

$ jolteon dump tests/fixtures/minimal.fit --canonical --message 20
message 20 | 0=11930465 | 1=-357913941 | 3=120 | 5=0 | 73=3000 | 78=2600 | 253=1100000000
message 20 | 0=11931465 | 1=-357912941 | 3=122 | 5=300 | 73=3000 | 78=2600 | 253=1100000001
message 20 | 0=11932465 | 1=-357911941 | 3=125 | 5=600 | 73=3000 | 78=2600 | 253=1100000002
```

Messages and fields print by number for now; names arrive with the activity model.

## Architecture

### From the watch to a number

```mermaid
flowchart LR
    subgraph sources["Sources"]
        api["Garmin Connect<br/>Personal API"]
        manual["Files exported<br/>by hand"]
    end
    files[("Activity files<br/>local folder")]
    decoder["Decoder<br/>bytes to messages"]
    model["Activity<br/>samples, laps, pauses"]
    metrics["Metrics<br/>pure functions"]
    cli["jolteon<br/>command line"]

    api -- "sync" --> files
    manual --> files
    files --> decoder
    decoder --> model
    model --> metrics
    metrics --> cli
    decoder -. "dump, check" .-> cli
    model -. "info, laps, records" .-> cli
```

The activity files are the only stored data. Everything the program prints is recomputed from
them.

### A pure core, I/O at the edges

The decoder, the model and the metrics take bytes and values and return values. They open no
file, make no request and read no clock, so every rule in them is tested with data built inside
the test. Files and the network live in two small modules at the edge; the network sits behind
one interface, replaced by a scripted fake in tests.

```mermaid
flowchart TB
    app["apps/jolteon<br/>arguments, composition, printing"]
    subgraph edges["Edges: files and network"]
        library["library<br/>find, read, store files"]
        garmin["garmin<br/>HttpClient port, API client, sync"]
    end
    subgraph core["Core: standard library only"]
        metrics["metrics"]
        activity["activity"]
        fit["fit"]
        profile["profile"]
        support["support"]
    end
    app --> garmin
    app --> library
    app --> metrics
    garmin --> library
    library --> activity
    library --> fit
    garmin --> support
    metrics --> activity
    activity --> fit
    activity --> profile
    fit --> support
```

### A FIT file, as the decoder reads it

```mermaid
flowchart LR
    header["File header<br/>12 or 14 bytes<br/>size, versions, .FIT"]
    subgraph records["Records"]
        def["Definition message<br/>byte order, message number,<br/>field number, size and type"]
        data1["Data message"]
        data2["Data message"]
        def --> data1 --> data2
    end
    crc["CRC-16<br/>2 bytes"]
    header --> def
    data2 --> crc
```

The format describes itself as it goes. A definition message says which fields the following
data messages carry, how wide each one is, and in which byte order. A data message is then just
those bytes, packed. The same slot can be redefined later in the file.

```mermaid
flowchart TD
    start["Read one record header byte"] --> kind{"Which kind?"}
    kind -- "definition" --> store["Parse the layout<br/>and bind it to its slot"]
    kind -- "data" --> lookup{"Is that slot<br/>defined?"}
    kind -- "compressed timestamp" --> lookup
    lookup -- "no" --> fail["Error with the byte offset"]
    lookup -- "yes" --> fields["Read each field<br/>with its size, type and byte order"]
    fields --> invalid["Turn each type's invalid marker<br/>into an absent value"]
    invalid --> keep["Keep the message,<br/>known or not"]
    store --> more{"Bytes left<br/>in the data section?"}
    keep --> more
    more -- "yes" --> start
    more -- "no" --> check["Compare the CRC"]
```

Every size comes from the file, so every size is compared with what is really there before it is
used.

### Sync

```mermaid
sequenceDiagram
    participant B as jolteon sync
    participant G as Garmin Connect
    participant L as Local folder
    B->>G: Exchange the API key for a token
    G-->>B: Token
    B->>G: List activities, newest first
    G-->>B: A page of activities
    loop each activity not yet in the folder
        B->>G: Download the activity
        G-->>B: ZIP with the original file
        B->>B: Unzip and check it decodes
        B->>L: Write to a temporary file, then rename
    end
    Note over B,L: Running it again writes nothing
```

## Commands

| Command | What it prints | Milestone |
|---|---|---|
| `jolteon check FILE...` | Whether each file is valid, or the error and its byte offset | M1 |
| `jolteon dump FILE` | Every message and field in the file | M1 |
| `jolteon info FILE` | Device, sport, start time, the watch's own totals, message counts | M2 |
| `jolteon laps FILE` | One row per lap | M2 |
| `jolteon records FILE --format csv` | One row per recorded sample | M2 |
| `jolteon summary FILE` | Computed totals next to the watch's | M3 |
| `jolteon splits FILE` | Pace and heart rate per kilometre | M3 |
| `jolteon zones FILE` | Time in each heart rate zone | M3 |
| `jolteon best FILE` | Fastest 400 m, 1 km, 5 km and longer; peak averages | M3 |
| `jolteon log DIR` | A weekly training log over a folder of activities | M3 |
| `jolteon sync` | New activities fetched into the local folder | M4 |

## Metrics

Each one is a pure function of the recorded samples and a few athlete values, with its
definition written next to its tests.

| Metric | In one line |
|---|---|
| Totals | Distance, active time, pace, time-weighted heart rate, with pauses left out |
| Elevation gain | Climbs summed once they exceed a threshold |
| Splits | Boundaries every kilometre, with the crossing time interpolated between samples |
| Time in zones | Active time attributed to five heart rate zones |
| Best efforts | Shortest time over each standard distance, found with a sliding window |
| Aerobic decoupling | How much speed per heartbeat drops from the first half to the second |
| Training load | Banister's training impulse from heart rate reserve |

The watch's own totals are read from the file and shown beside the computed ones.

## Design choices

Each one has a record under [`docs/adr/`](docs/adr/README.md) with the context, the alternatives
and the cost.

- **C++23**, built with GCC 15 and Clang 21, warnings as errors ([ADR-0001](docs/adr/0001-cpp23-language-baseline.md)).
- **A pure core with I/O at the edges**, and one port for the network ([ADR-0002](docs/adr/0002-pure-core-io-at-the-edges.md)).
- **The decoder is written from the byte level** and compared with a reference implementation ([ADR-0003](docs/adr/0003-fit-decoder-from-the-byte-level.md)).
- **Expected failures are values** (`std::expected`); exceptions are for start-up only ([ADR-0004](docs/adr/0004-expected-failures-are-values.md)).
- **Field values are a `std::variant`**, and data the tables do not know is preserved ([ADR-0005](docs/adr/0005-field-values-as-variants.md)).
- **Files are the source of truth**; sync is incremental and idempotent ([ADR-0006](docs/adr/0006-files-are-the-source-of-truth.md)).
- **One pinned toolchain image** provides every dependency from distribution packages ([ADR-0007](docs/adr/0007-cmake-presets-and-toolchain-image.md)).
- **`make check` is the contract**, locally and in CI ([ADR-0008](docs/adr/0008-quality-gates.md)).
- **Personal data never enters the repository** ([ADR-0009](docs/adr/0009-personal-data-stays-out.md)).
- **Metrics are pure functions with written definitions** ([ADR-0012](docs/adr/0012-metrics-as-pure-functions.md)).

## Tech stack

| Area | Technology | Role |
|---|---|---|
| Language | C++23 | Everything |
| Compilers | GCC 15, Clang 21 | Both must build every change |
| Build | CMake presets, Ninja, Make | One preset per build flavour; `make` is the command surface |
| Tests | GoogleTest | Unit tests; inputs built in the test |
| Analysis | clang-format, clang-tidy, ASan, UBSan, libFuzzer | The gate |
| Command line | CLI11 | Subcommands and options |
| Network | libcurl, nlohmann/json, libzip | Inside the sync adapter only |
| CI | GitHub Actions | The same gate, in the same image |

## Building and testing

The only requirement is Docker.

```sh
make dev-image      # build the reference toolchain image (Ubuntu 26.04, GCC 15, Clang 21)
make docker-check   # run the full gate inside it
make dev-shell      # or open a shell in the image and work there
```

On a host that has the toolchain installed:

```sh
make check          # format check, build, static analysis, tests, sanitizer tests
make help           # every other target
```

## Engineering practices

- [Conventional Commits](https://www.conventionalcommits.org); every commit on `main` passes the gate on its own.
- One pull request per milestone, merged by rebase so history stays linear.
- [SemVer](https://semver.org/) tags and a hand-written [changelog](CHANGELOG.md); each tag publishes a GitHub Release.
- Decisions are recorded in [`docs/adr/`](docs/adr/README.md).
- [`AGENTS.md`](AGENTS.md) holds the conventions, the invariants and the commands.

## Privacy

An activity file holds a GPS trace, heart data and a device serial number. None of that is in
this repository. Every fixture and example is synthetic, generated by code in the tree from a
fixed seed on made-up coordinates, and CI refuses any activity file outside the fixture and
example folders. The API key is read from the environment or a file and never written anywhere.

## Scope and limits

- The decoder handles the file structure completely and names the messages and fields of an
  activity. Other messages are kept and printed by number.
- Profile-level expansions (subfields, components, accumulated fields) and developer fields are
  not decoded yet; their bytes are preserved.
- The metrics are arithmetic over recorded samples. They are not medical advice.
- `sync` works with the account owner's own Personal API key and nothing else.
- Nothing here is deployed. The repository is the product.

FIT is a protocol by Garmin. This project is not affiliated with or endorsed by Garmin, and
contains no code or files from Garmin's SDK. The name is borrowed from a Pokémon; this project is
not affiliated with Nintendo, Creatures, GAME FREAK or The Pokémon Company.

## License

[MIT](LICENSE)
