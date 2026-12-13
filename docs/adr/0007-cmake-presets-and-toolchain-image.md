# ADR-0007 — CMake presets and distribution packages in one toolchain image

- **Status:** Accepted
- **Date:** 2026-12-11

## Context

The project needs two compilers, a formatter, a static analyser, sanitizer runtimes, a test
framework and a handful of third-party libraries. "Works on my machine" is the failure to avoid:
the gate (ADR-0008) only means something if the developer and CI run it with the same tools.

Options for dependencies:

| Option | Verdict |
|---|---|
| A C++ package manager (vcpkg, Conan) | Rejected: a second tool and a second version universe for a handful of dependencies |
| CMake `FetchContent` | Rejected: needs the network at configure time and rebuilds libraries from source |
| Distribution packages in a pinned container image | **Chosen** |

## Decision

- **Build system:** CMake (3.28 or newer) with Ninja. One preset per build flavour: `dev`,
  `release`, `asan`, `tidy`, `coverage`, `fuzz`. The `Makefile` is a thin command surface over
  the presets.
- **Toolchain image:** `docker/Dockerfile`, from `ubuntu:26.04`. It is the development
  environment and the CI environment.
- **Dependencies come from that distribution's packages**, found with `find_package`. Versions
  checked 2026-12-11: GCC 15.2, Clang 21.1, CMake 4.2, Ninja 1.13, GoogleTest 1.17, CLI11 2.6,
  libcurl 8.18, libzip 1.11.
- **The core has no dependencies** (ADR-0002), so the decoder, the model and the metrics build
  anywhere a C++23 compiler exists.
- **The reference decoder** used to check this one (ADR-0003) is installed in the image as a
  tool. It is not a build dependency.

## Consequences

- Library versions are whatever the distribution ships.
- Upgrading everything is one pull request that changes the base image tag, with the gate as
  the judge.
- Native builds outside the image (macOS with Homebrew, other distributions) are possible and
  not guaranteed. The image is the reference.
- No network access is needed to configure or build once the image exists.

## Reversal

Adopting a package manager later replaces the `apt` layer and leaves the `find_package` calls
as they are.
