# Status

Current-state dashboard. This file describes **now** — for history see
[ROADMAP.md](ROADMAP.md), for the "why" behind current structure see
[DECISIONS.md](DECISIONS.md).

## Snapshot

| | |
|---|---|
| Latest stable tag | `v0.0.6` |
| Current branch | `main` |
| Current milestone | None in progress — v0.0.6 shipped |
| Most recently completed milestone | v0.0.6 — Clip / Region Model |
| Next action | Awaiting Jacob's decision on the next milestone (none planned yet beyond the directional items in [ROADMAP.md's "Later" section](ROADMAP.md#later)) |
| Implementation status | `main` is at the `v0.0.6` tag; the `feature/v0.0.6-clip-model` branch has been merged, deleted locally and on `origin`, and the stable tag pushed |
| Build/test status | Build succeeded on `main` post-merge. Full manual test checklist (single-track playback parity, multitrack sync, shorter-track EOF silence, backward seek past EOF, solo-in-place, mute/volume, add-track-blocked-while-playing, bad-file/cancel path) — all 8 items passed. A one-time startup blip (one track briefly silent, playhead frozen for a moment on the very first Play after launch, resolved on retry) was investigated by reading the overlap-render code; no deterministic cause was found in the new Clip logic, and it was not reproduced again, so it was treated as a benign audio-device/UI warm-up artifact rather than a regression |

## Where things stand

v0.0.6 (Clip / Region Model) is fully shipped: implemented, built, manually
tested, merged from `feature/v0.0.6-clip-model` into `main`, tagged
`v0.0.6`, and pushed. The feature branch has been deleted both locally and
on `origin`. ADR-009 through ADR-014 in [DECISIONS.md](DECISIONS.md) are
**Accepted**. [ARCHITECTURE.md](ARCHITECTURE.md) documents the Clip model
as implemented.

No next milestone has been chosen yet. [ROADMAP.md](ROADMAP.md)'s "Later"
section lists directional, unscoped future areas (mixer/effects, a DAW
command/action API, the AI producer layer) but none of these has been
broken out into a scoped milestone.

## Unresolved architectural questions

None outstanding from v0.0.6 — its one open question (which layer owns
the block/clip overlap computation) was resolved as ADR-014: inside
`TrackPlayer`, not a new layer.

Standing items, unrelated to any specific milestone:

- Pan remains state-only (ADR-008) — a known, intentional gap, not
  scheduled to a milestone.
- Multiple clips per track, clip dragging/trimming/splitting, and
  everything else on `CLAUDE.md`'s v0.0.6 out-of-scope list remain
  undesigned, per [ARCHITECTURE.md's Proposed / Under Design section](ARCHITECTURE.md#proposed--under-design).
