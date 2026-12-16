# jolteon

Decode what a sports watch recorded, down to the byte, and measure the training in it.

A command-line tool in modern C++23. It reads the FIT files a watch writes with a decoder written
from the byte level, turns them into typed activities, and computes training metrics from the
recorded samples: splits, time in heart rate zones, best efforts, training load. New activities
come straight from one's own Garmin Connect account.

<p align="center">
  <a href="https://github.com/iandresfv/jolteon/actions/workflows/ci.yml"><img alt="CI" src="https://github.com/iandresfv/jolteon/actions/workflows/ci.yml/badge.svg"></a>
  <a href="https://en.cppreference.com/w/cpp/23"><img alt="C++23" src="https://img.shields.io/badge/C++-23-00599C?logo=cplusplus&logoColor=white"></a>
  <a href="https://gcc.gnu.org/"><img alt="GCC 15.2" src="https://img.shields.io/badge/GCC-15.2-A42E2B?logo=gnu&logoColor=white"></a>
  <a href="https://clang.llvm.org/"><img alt="Clang 21.1" src="https://img.shields.io/badge/Clang-21.1-262D3A?logo=llvm&logoColor=white"></a>
  <a href="https://cmake.org/"><img alt="CMake 4.2" src="https://img.shields.io/badge/CMake-4.2-064F8C?logo=cmake&logoColor=white"></a>
  <a href="https://google.github.io/googletest/"><img alt="GoogleTest 1.17" src="https://img.shields.io/badge/GoogleTest-1.17-4285F4?logo=google&logoColor=white"></a>
  <a href="https://releases.ubuntu.com/26.04/"><img alt="Ubuntu 26.04" src="https://img.shields.io/badge/Ubuntu-26.04-E95420?logo=ubuntu&logoColor=white"></a>
  <a href="LICENSE"><img alt="License: MIT" src="https://img.shields.io/badge/License-MIT-yellow.svg"></a>
</p>

<p align="center">
  <img src="assets/terminal/summary.svg" alt="jolteon summary and jolteon splits on the example run: computed totals next to the watch's, then one row per kilometre" width="100%">
</p>

## Contents

- [Why](#why)
- [Try it](#try-it)
- [Your own activities](#your-own-activities)
- [Devices](#devices)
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

## Try it

The only requirement is Docker. The example is a synthetic 5 km run.

```sh
make dev-image      # once: build the toolchain image
make dev-shell      # open a shell inside it
make build
alias jolteon=./build/dev/apps/jolteon/jolteon

jolteon summary examples/morning-run.fit --max-hr 190 --rest-hr 50
```

The metrics are computed from the samples and printed next to what the watch itself recorded. A
disagreement is shown, not hidden: in the example the computed ascent counts the altimeter's noise
a little differently from the watch.

`dump` shows a message as the decoder sees it, with names and units, or as the canonical line that
is compared with Garmin's reference decoder. A damaged file is reported with the byte where it
stops making sense:

<p align="center">
  <img src="assets/terminal/decoder.svg" alt="jolteon dump printing one record with names and units and as a canonical line, then jolteon check reporting a truncated file at byte 2000" width="100%">
</p>

Zones, best efforts and the weekly log:

<p align="center">
  <img src="assets/terminal/training.svg" alt="jolteon zones, jolteon best and jolteon log on the example run" width="100%">
</p>

Athlete values can also live in a file of `key = value` lines (see
[`docs/metrics.md`](docs/metrics.md#athlete-values)). Every image here is the program's real
output, drawn by `make screenshots`.

## Your own activities

`jolteon sync` downloads the activities of one's own Garmin Connect account. It needs a Personal
API key:

1. Signed in to Garmin Connect on the web, open the
   [Personal API Key page](https://connect.garmin.com/app/settings/personalApiToken).
2. Select **Create Key**, accept the terms, choose when it expires and select **Create**.
3. Copy the key. Garmin shows it only once.
4. Run `cp .env.example .env` and paste the key after `GARMIN_PERSONAL_API_KEY=`. Git ignores
   `.env`.
5. Open `make dev-shell` again, which passes the key to the container, set the alias and run
   `jolteon sync`.

```console
$ jolteon sync
stored data/activities/2026/2026-11-08T070000Z_100000003.fit
stored data/activities/2026/2026-11-06T063000Z_100000002.fit
stored data/activities/2026/2026-11-04T064500Z_100000001.fit
3 new, 0 already present, 0 rejected
```

The identifiers above are made up. A second run downloads nothing, and `--limit`, `--since` and
`--full` control how far back it goes. A file exported by hand from Garmin Connect works too: put
it anywhere under `data/activities/`.

## Devices

The personal activities behind this project were recorded with these three devices:

| | Device | Role | Firmware |
|:---:|---|---|---|
| <img src="assets/devices/marq-athlete-gen-2-carbon.webp" alt="MARQ Athlete (Gen 2) Carbon Edition" width="110"> | **MARQ Athlete (Gen 2)**<br/>Carbon Edition | Main watch | 28.08 |
| <img src="assets/devices/fenix-7x-sapphire-solar.webp" alt="fēnix 7X Sapphire Solar" width="110"> | **fēnix 7X**<br/>Sapphire Solar | Second watch | 17.28 |
| <img src="assets/devices/hrm-pro-plus.png" alt="HRM-Pro Plus" width="110"> | **HRM-Pro Plus** | Chest strap: heart rate and running dynamics | 8.90 |

On real recordings the decoder gives exactly the same messages as Garmin's own. The recordings stay
private; `make reference-check DIR=…` runs the same comparison over any folder of activities.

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
one interface, replaced by a scripted fake in tests. Each command is a function of its own,
tested by what it prints ([ADR-0013](docs/adr/0013-commands-are-a-tested-library.md)).

```mermaid
flowchart TB
    app["apps/jolteon<br/>arguments, commands, printing"]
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
    app --> activity
    app --> fit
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

| Command | What it does |
|---|---|
| `jolteon check FILE...` | Whether each file is valid, or the error and its byte offset |
| `jolteon dump FILE` | Every message and field in the file |
| `jolteon info FILE` | Device, sport, start time, the watch's own totals, message counts |
| `jolteon laps FILE` | One row per lap |
| `jolteon records FILE --format csv` | One row per recorded sample |
| `jolteon summary FILE` | Computed totals next to the watch's |
| `jolteon splits FILE` | Pace and heart rate per kilometre |
| `jolteon zones FILE` | Time in each heart rate zone |
| `jolteon best FILE` | Fastest 400 m, 1 km, 5 km and longer; peak averages |
| `jolteon log DIR` | A weekly training log over a folder of activities |
| `jolteon sync` | New activities fetched into the local folder |

## Metrics

Each one is a pure function of the recorded samples and a few athlete values. The exact
definitions, thresholds and defaults are in [`docs/metrics.md`](docs/metrics.md).

| Metric | In one line |
|---|---|
| Totals | Distance, active time, pace, time-weighted heart rate, with pauses left out |
| Elevation gain | Climbs summed once they exceed a threshold |
| Splits | Boundaries every kilometre, with the crossing time interpolated between samples |
| Time in zones | Active time attributed to five heart rate zones |
| Best efforts | Shortest time over each standard distance, found with a sliding window |
| Peak averages | Highest time-weighted heart rate and power over 1, 5 and 20 minutes |
| Aerobic decoupling | How much speed per heartbeat drops from the first half to the second |
| Training load | Banister's training impulse from heart rate reserve |
| Training log | Weekly totals and load, and the last 7 days' load against the last 28 days' |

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
- **Commands are a tested library**; `main` only puts the pieces together ([ADR-0013](docs/adr/0013-commands-are-a-tested-library.md)).

## Tech stack

| | Technology | Role |
|:---:|---|---|
| <img src="assets/icons/cplusplus.svg" alt="" width="18"> | C++23 | Everything |
| <img src="assets/icons/gnu.svg" alt="" width="18"> | [GCC 15.2](https://gcc.gnu.org/) + [Clang 21.1](https://clang.llvm.org/) | Both must build every change, warnings as errors |
| <img src="assets/icons/cmake.svg" alt="" width="18"> | [CMake 4.2](https://cmake.org/) + [Ninja 1.13](https://ninja-build.org/) | One preset per build flavour, behind a `Makefile` |
| <img src="assets/icons/google.svg" alt="" width="18"> | [GoogleTest 1.17](https://google.github.io/googletest/) | Unit tests; inputs built in the test |
| <img src="assets/icons/llvm.svg" alt="" width="18"> | [clang-format, clang-tidy](https://clang.llvm.org/extra/clang-tidy/) + [libFuzzer](https://llvm.org/docs/LibFuzzer.html) | Formatting, static analysis, fuzzing of the decoder |
| <img src="assets/icons/default.svg" alt="" width="18"> | [ASan, UBSan](https://clang.llvm.org/docs/AddressSanitizer.html) + [Valgrind 3.26](https://valgrind.org/) | Memory errors and undefined behaviour |
| <img src="assets/icons/default.svg" alt="" width="18"> | [CLI11 2.6](https://github.com/CLIUtils/CLI11) | Subcommands and options |
| <img src="assets/icons/curl.svg" alt="" width="18"> | [libcurl 8.18](https://curl.se/libcurl/) + [nlohmann/json 3.11](https://github.com/nlohmann/json) + [libzip 1.11](https://libzip.org/) | The Garmin Connect client; nothing else includes them |
| <img src="assets/icons/docker.svg" alt="" width="18"> | [Docker](https://www.docker.com/), on Ubuntu 26.04 | One toolchain image, locally and in CI |
| <img src="assets/icons/githubactions.svg" alt="" width="18"> | [GitHub Actions](https://github.com/features/actions) | The same gate on every change |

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
- Small commits, one logical change each, on a linear history.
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
- Nothing here is deployed. It runs on one's own machine, over one's own files.

FIT is a protocol by Garmin. This project is not affiliated with or endorsed by Garmin, and
contains no code or files from Garmin's SDK. The name is borrowed from a Pokémon; this project is
not affiliated with Nintendo, Creatures, GAME FREAK or The Pokémon Company. Device images belong to
Garmin.

## License

[MIT](LICENSE)
