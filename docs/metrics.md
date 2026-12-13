# Metric definitions

Every number `jolteon` computes from an activity, defined once. The code is in
[`src/jolteon/metrics/`](../src/jolteon/metrics); each definition has tests under
[`tests/metrics/`](../tests/metrics) whose expected values are worked out by hand in the test.

A metric that cannot be computed is absent, never zero: a run without a heart rate strap has no
average heart rate, and a 5 km run has no best 10 km. Thresholds are parameters; the defaults
are given below.

## Active time

Two consecutive samples form an **interval**. Its active time is its length minus the part any
pause covers; an interval with no active time left is left out. Pauses come from the watch's
timer stop and start events. Every metric below counts active intervals only.

The **active clock** of a sample is the active time from the first sample to it.

## Totals

| Value | Definition |
|---|---|
| Distance | The last recorded distance minus the first |
| Time | The sum of active interval lengths |
| Elapsed | The last sample's time minus the first's, pauses included |
| Average speed and pace | Distance over time, and its inverse per kilometre |
| Average heart rate | Each interval weighted by its active time, at the heart rate of its later sample |
| Maximum heart rate | The highest heart rate recorded in any sample |

## Elevation gain

Altitude is followed from the last low point. A climb is counted once the altitude has risen by
the threshold above that low point, and closed once it falls by the threshold below its high
point; the climb adds its high point minus its low point. Noise smaller than the threshold adds
nothing. Default threshold: **2 m**.

## Splits

A boundary falls every *L* metres from the first recorded distance (default **1000 m**). The
active clock and the altitude at a boundary are interpolated linearly between the two samples
around it. Per split:

- time: the active clock at its end minus at its start;
- pace: time over distance;
- heart rate: each interval weighted by the active time it spends inside the split;
- climb: the altitude at its end minus at its start.

The last split holds whatever distance is left after the last boundary.

## Time in zones

Zones are given by their upper bounds in beats per minute, from the athlete's `zones`, or else
as **60, 70, 80, 90 and 100 %** of the maximum heart rate. Each active interval counts towards
the zone of its later sample's heart rate; a rate above the last bound counts in the last zone.

## Best efforts

For 400 m, 1 km, 1 mile, 5 km, 10 km, half marathon (21 097.5 m) and marathon (42 195 m): the
shortest active time in which the activity covered that distance. Two indices walk the curve of
distance against active clock once; for each start, the moment the target distance is reached is
interpolated between the two samples around it. A distance longer than the activity has no
result.

## Peak averages

The highest average heart rate, and power when recorded, over **1, 5 and 20 minutes** of active
time. The same two-index walk runs over the running sum of heart rate times active time, so the
average is time-weighted. A window longer than the activity has no result.

## Aerobic decoupling

Active time is split at its middle; the interval that holds the middle is shared out between
the two halves in proportion. In each half, efficiency is average speed over average heart rate.
The result is

    (efficiency of the first half − efficiency of the second) / efficiency of the first × 100

in percent. A positive value means the second half took more heartbeats for the same speed.
It needs both distance and heart rate.

## Training load

Banister's training impulse. For each active interval with a heart rate:

    x = (heart rate − resting heart rate) / (maximum heart rate − resting heart rate), clamped to [0, 1]
    load += minutes × x × 0.64 × e^(1.92 x)

with the coefficients **0.86 and 1.67** for a female athlete. The load is absent unless both the
maximum and the resting heart rate are known.

## Training log

Each activity is placed on the calendar day of its start as the watch's clock showed it: the
start in UTC plus the offset the file records between the watch's local time and UTC. Per ISO
week (Monday to Sunday, numbered by the year its Thursday falls in), from the first activity's
week to the last one's, empty weeks included: the number of activities, distance, time and load.

As of the last activity's day *D*:

- 7-day load: the load of the activities on *D* and the six days before it;
- 28-day load: the same over 28 days;
- ratio: the 7-day load over the weekly average of the 28-day load,
  `7-day / (28-day / 4)`, absent when the 28-day load is zero.

The same activity found twice in a folder, identified by the device's serial number and the
file's creation time, is counted once.

## Athlete values

Maximum heart rate, resting heart rate, sex and zone bounds come from command-line flags or from
a file of `key = value` lines:

```
max_hr = 190
rest_hr = 50
sex = female
zones = 120, 140, 155, 170, 190
```

A flag replaces the file's value. An unknown key, a key given twice or a value out of range is
an error with its line number.
