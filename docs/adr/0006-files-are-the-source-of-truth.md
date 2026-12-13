# ADR-0006 — Files are the source of truth; sync is incremental and idempotent

- **Status:** Accepted
- **Date:** 2026-12-11

## Context

Activities reach this program in more than one way: fetched from a web service, exported by
hand, copied from a device. Whatever the route, what arrives is the file the watch wrote.

A tool like this usually grows a database early: decoded samples, computed metrics, sync state.
Every table is then a second copy of something, and a change to a metric's definition means a
migration.

The web service used first, the Garmin Connect Personal API, is reached with a key that belongs
to the account owner. It publishes no rate limits and may refuse requests.

## Decision

- **The activity files are the only stored data**, one file per activity in a local folder,
  named by start time and identifier.
- **Everything shown is recomputed from the files.** No decoded sample and no metric is stored.
- **Sync only adds files.** It lists activities newest first, downloads the ones that are not in
  the folder, and stops when it reaches what it already has.
- **A file is stored only after it decodes**, and is written to a temporary name and then
  renamed, so the folder never holds half a file.
- **The folder is the sync state.** There is no cursor to lose and nothing to reconcile.
  Running sync twice changes nothing the second time.
- **The client is polite**: one request at a time, a pause between downloads, a small default
  limit, and a stop on the first refusal with what was written left in place.
- **The same activity arriving twice** (synced and exported by hand) is recognised by the
  device serial number and creation time inside the file.
- **The web service sits behind a port** (ADR-0002). Files from any other source need no code:
  they are put in the folder.

## Consequences

- Changing the definition of a metric changes every past result at once, with no migration.
- The folder can be backed up, moved or inspected with ordinary tools.
- A report over a long history decodes every file again. That is seconds for years of
  activities; if it ever is not, a cache that can be deleted at any time is the answer, not a
  second source of truth.
- Deleting a file and running sync brings it back.

## Reversal

Adding a store later does not invalidate the files; it would be built from them.
