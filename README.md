# jolteon

A training-data tool in modern C++23. It decodes the activity files a sports watch writes, byte
by byte, turns them into typed activities, and computes training metrics from the recorded
samples: splits, time in heart rate zones, best efforts, training load.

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
| M2 — Activities | Typed activities with samples, laps and pauses; `info`, `laps`, `records`; decoder compared with a reference implementation | `v0.3.0` | Done |
| M3 — Training metrics | Splits, zones, best efforts, decoupling, load, weekly log; `summary`, `splits`, `zones`, `best`, `log` | `v0.4.0` | Done |
| M4 — Garmin sync | `sync`: new activities from the Garmin Connect Personal API into a local folder | `v0.5.0` | Done |

## Try it

Inside the toolchain image (`make dev-image`, `make dev-shell`, then `make build` and
`alias jolteon=./build/dev/apps/jolteon/jolteon`), on the synthetic example in `examples/`:

```console
$ jolteon info examples/morning-run.fit
device        development, Synthetic Watch, product 1, software 12.34, serial hidden
sport         running / street
start         2026-11-08T07:00:00Z
samples       1448 (heart rate 1448, position 1448, distance 1448, speed 1448, altitude 1448, cadence 1448, power 0)
laps          5
sessions      1
pauses        1 (0:30 in total)
beat-to-beat  0 intervals

watch totals
  elapsed         24:37
  timer           24:07
  distance        5.00 km
  avg pace        4:49 /km
  avg heart rate  150 bpm
  max heart rate  164 bpm
  ascent          30 m
  descent         30 m
  calories        352 kcal

messages
  file_id (0)          1
  sport (12)           1
  session (18)         1
  lap (19)             5
  record (20)       1448
  event (21)           4
  device_info (23)     1
  activity (34)        1

$ jolteon laps examples/morning-run.fit
lap  start  time  elapsed  distance      pace  avg hr  max hr  cadence  ascent  intensity  trigger
  1   0:00  5:07     5:07   1.00 km  5:07 /km     137     151       85      12  active     distance
  2   5:07  4:49     4:49   1.00 km  4:50 /km     150     152       86       3  active     distance
  3   9:56  4:50     5:20   1.00 km  4:50 /km     151     154       87       6  active     distance
  4  15:16  4:46     4:46   1.00 km  4:46 /km     152     155       88       9  active     distance
  5  20:02  4:35     4:35   1.00 km  4:34 /km     161     164       89       0  active     session_end
```

`dump` shows one message as the decoder sees it, with names and units, with `--raw` numbers, or
as the canonical line that is compared with Garmin's reference decoder:

```console
$ jolteon dump examples/morning-run.fit --message 20 --limit 1
file 1: header_size=14 protocol=2.0 profile=21.223 data_size=39691 messages=1462
message 20 (record) local=4 offset=322
  253 timestamp                 = 2026-11-08T07:00:00Z
    0 position_lat              = 1.0000000 deg
    1 position_long             = -30.0000000 deg
    5 distance                  = 0 m
   73 enhanced_speed            = 3.24 m/s
   78 enhanced_altitude         = 20 m
    3 heart_rate                = 106 bpm
    4 cadence                   = 84 rpm

$ jolteon dump examples/morning-run.fit --message 20 --limit 1 --canonical
message 20 | 0=11930465 | 1=-357913941 | 3=106 | 4=84 | 5=0 | 73=3240 | 78=2600 | 253=1163055600

$ tools/reference_check.sh build/dev/apps/jolteon/jolteon /opt/reference/bin/python examples/morning-run.fit
examples/morning-run.fit: agrees on 1462 messages
```

A damaged file is reported with the byte where it stops making sense:

```console
$ head -c 2000 examples/morning-run.fit > build/truncated.fit
$ jolteon check build/truncated.fit
build/truncated.fit: truncated_data at byte 2000: the input ends before the data section and file CRC the header declares
```

`records` prints one row per sample, as a table or as CSV for other tools.

The metrics are computed from the samples and printed next to what the watch itself recorded.
A disagreement is shown, not hidden: here the computed ascent counts the altimeter's noise a
little differently from the watch.

```console
$ jolteon summary examples/morning-run.fit --max-hr 190 --rest-hr 50
                computed     watch
distance         5.00 km   5.00 km
time               24:07     24:07
elapsed            24:37     24:37
pace            4:49 /km  4:49 /km
avg heart rate   150 bpm   150 bpm
max heart rate   164 bpm   164 bpm
ascent              31 m      30 m

decoupling  2.3 %
load        44

$ jolteon splits examples/morning-run.fit
split  distance  time      pace  avg hr  climb
    1   1.00 km  5:07  5:07 /km     137  +12 m
    2   1.00 km  4:50  4:50 /km     150   -6 m
    3   1.00 km  4:50  4:50 /km     151   +0 m
    4   1.00 km  4:46  4:46 /km     152   +6 m
    5   1.00 km  4:34  4:34 /km     161  -12 m

$ jolteon zones examples/morning-run.fit --max-hr 190
zone    up to   time  share
   1  114 bpm   0:29    2 %
   2  133 bpm   1:20    6 %
   3  152 bpm  14:23   60 %
   4  171 bpm   7:55   33 %
   5  190 bpm   0:00    0 %

$ jolteon log examples/ --max-hr 190 --rest-hr 50
week      starts      activities  distance   time  load
2026-W45  2026-11-02           1   5.00 km  24:07    44

as of 2026-11-08
7-day load     44
28-day load    44
ratio        4.00
```

`best` prints the fastest 400 m, 1 km, mile, 5 km and longer, and the highest average heart rate
over 1, 5 and 20 minutes. Athlete values can also live in a file of `key = value` lines (see
[`docs/metrics.md`](docs/metrics.md#athlete-values)).

`sync` needs a Personal API key for one's own Garmin Connect account, in
`GARMIN_PERSONAL_API_KEY` or in a file named with `--key-file` (`make dev-shell` passes `.env`
into the container). A first run against an account with three activities, then a second one
(identifiers made up):

```console
$ jolteon sync
stored data/activities/2026/2026-11-08T070000Z_100000003.fit
stored data/activities/2026/2026-11-06T063000Z_100000002.fit
stored data/activities/2026/2026-11-04T064500Z_100000001.fit
3 new, 0 already present, 0 rejected

$ jolteon sync
0 new, 3 already present, 0 rejected
```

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

| Area | Technology | Role |
|---|---|---|
| Language | C++23 | Everything |
| Compilers | GCC 15, Clang 21 | Both must build every change |
| Build | CMake presets, Ninja, Make | One preset per build flavour; `make` is the command surface |
| Tests | GoogleTest | Unit tests; inputs built in the test |
| Analysis | clang-format, clang-tidy, ASan, UBSan, libFuzzer | The gate |
| Command line | CLI11 | Subcommands and options |
| Network | libcurl, nlohmann/json, libzip | Inside the `garmin` module only |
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
- Nothing here is deployed. It runs on one's own machine, over one's own files.

FIT is a protocol by Garmin. This project is not affiliated with or endorsed by Garmin, and
contains no code or files from Garmin's SDK. The name is borrowed from a Pokémon; this project is
not affiliated with Nintendo, Creatures, GAME FREAK or The Pokémon Company.

## License

[MIT](LICENSE)
