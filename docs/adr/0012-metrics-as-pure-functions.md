# ADR-0012 — Metrics are pure functions with written definitions

- **Status:** Accepted
- **Date:** 2026-12-11

## Context

An activity file already contains totals the watch computed: distance, time, average heart
rate, ascent. It would be possible to print those and stop.

The watch's algorithms are not public, differ between models and firmware versions, and cannot
be asked a new question. "How fast was my best kilometre", "how much time above 160 beats", "how
did this month compare with the last" are answered from the samples, not from the totals.

Numbers of this kind are easy to get subtly wrong: a pause counted as running, a split boundary
that falls between two samples, an average that weights a five-second gap like a one-second
one.

## Decision

- **Each metric is a function of an activity and a few athlete values**, with no other input: no
  clock, no file, no global setting. The same activity always gives the same number.
- **Each has a written definition**, stated once next to its tests, including what counts as
  active time, how a boundary between samples is interpolated, and what every threshold is.
  Thresholds are parameters with defaults, not constants buried in the code.
- **Each has tests whose expected values are computed by hand** in the test, from an activity
  small enough to check on paper, including the edges: no heart rate, one sample, a pause inside
  a split, a target longer than the activity.
- **The watch's totals are kept and shown next to the computed ones.** A disagreement is
  information, not something to hide.
- **A metric that cannot be computed is absent**, not zero: no best 10 km in a 5 km run.
- **Published formulas are used as published** and named (Banister's training impulse for
  load), not adjusted to match a device.

## Consequences

- The numbers will not match the watch's or a vendor's app exactly, and the program does not try
  to make them.
- A definition can be changed and every past activity re-evaluated at once (ADR-0006).
- Nothing here is a physiological model. The metrics are arithmetic over recorded samples.

## Reversal

A metric is one function and its tests; removing or replacing one touches nothing else.
