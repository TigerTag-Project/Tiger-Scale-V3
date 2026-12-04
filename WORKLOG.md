# Worklog — since the last checkpoint

The single source of truth for everything done since the last commit. Read it at
the start of a session; append to it the moment a change is done, never in a
batch at the end.

The headings match [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), so
at release time this file is synthesised into the `CHANGELOG.md` entry and the
release note in `docs/release-notes/` without being re-derived from the diff.

Keep it clean as you go: describe the **end state**, not the journey. An "Added
X" and a later "Fixed X" from the same cycle collapse into one entry. Anything
reverted disappears entirely — it never shipped. One bullet, one logical change,
always naming the files touched.

Reset this file to the header above at each checkpoint. Nothing is lost: the raw
log lives in git history and the synthesised entry lives in the changelog.

---

### Added

- Each completed weighing is reported to TigerTag's analytics as a chip scan (Xano `analytics/tag`, contract v2: `Operation: read`, `App`/`Reader: scale`, `Device: TigerScale V3`, the chip's UID, format, product/brand/material ids and net weight), so a scale's weighings count in a brand's dashboard. Sent by `cloudWorkerTask` after the weight is written, fire-and-forget, one per chip per minute; the chip ids are kept from the RFID read in `gChipIds` and snapshotted on the loop thread (`prepareWeighingScan`, `reportWeighingScan`) (`TigerTagSplashESP32/TigerTagSplashESP32.ino`, `docs/CLOUD.md`).

### Changed

- The share picture is tigersystem.io's TigerScale card (`https://tigersystem.io/en/tigerscale/opengraph-image`), the same as the Hub's own page, instead of the site's own `og.jpg` (`web-installer/index.html`).
- The docs no longer say the scale is usable without an account: the weigh workflow only starts with a linked TigerSystem account (`IDLE→SCANNING` requires `firebaseAuth`), so the README feature list, `docs/CLOUD.md` ("An account is required to weigh") and `docs/MAKERWORLD.md` say so; the local brand / material lookups stay described (`README.md`, `docs/CLOUD.md`, `docs/MAKERWORLD.md`).
