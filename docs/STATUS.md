# Status

Current-state dashboard. This file describes **now** — for history see
[ROADMAP.md](ROADMAP.md), for the "why" behind current structure see
[DECISIONS.md](DECISIONS.md).

> Generated during a documentation-bootstrap session (see git note below on
> tooling limitations for this pass). Re-verify branch/build status with
> `git status` / a fresh build before treating this as authoritative on any
> future date.

## Snapshot

| | |
|---|---|
| Latest stable tag | `v0.0.5` |
| Current branch | `feature/v0.0.6-clip-model` |
| Current milestone | v0.0.6 — Clip / Region Model |
| Current milestone phase | Final design / implementation design (architecture analysis and specialist research complete; concrete implementation design and Jacob's approval still pending) |
| Most recently completed milestone | v0.0.5 — Multitrack Playback Foundation |
| Next action | Have Claude Code produce a final, concrete implementation design for v0.0.6 using the reconciled design direction below; Command Center reviews it; Jacob approves; only then does implementation begin |
| Implementation status | No v0.0.6 source changes yet — `feature/v0.0.6-clip-model` was branched from `main` and has no commits beyond the v0.0.5 merge. All v0.0.6 work so far is design/research, not committed code |
| Build/test status | Not verified during this documentation session (per task scope: no build performed). Last known-good state is the `v0.0.5` tag |

## Where things stand

`main` and `feature/v0.0.6-clip-model` currently point at the same commit —
the branch exists but no v0.0.6 work has been committed to it. `Source/`
contains only the v0.0.5 implementation (`AudioEngine`, `TrackPlayer`,
`Track`, `TrackComponent`, `WaveformDisplay`, `TimelineMapping`,
`MainComponent`, `Main`); there is no `Clip` type yet anywhere in the tree.

Design work for v0.0.6 is further along than code: an initial architecture
analysis (Claude Code) and two specialist research passes (`daw-researcher`,
`audio-dsp-researcher`) have been completed and reconciled into a single
recommended direction. None of it is implemented, and none of it is final —
see [ARCHITECTURE.md's Proposed / Under Design section](ARCHITECTURE.md#proposed--under-design)
for the reconciled direction and [DECISIONS.md](DECISIONS.md) (ADR-009
through ADR-013) for the individual decisions, all still **Proposed**
pending a concrete implementation design and Jacob's approval.

This documentation-reconciliation pass only updates `docs/` to reflect that
already-completed design/research work. No C++ source, `CMakeLists.txt`,
or build output was touched.

## Unresolved architectural questions (v0.0.6)

Research has answered most of the questions this file previously listed as
open (see [docs/research/audio-dsp.md](research/audio-dsp.md) for the
detail). What's still genuinely unresolved, going into final implementation
design:

- The reconciled direction says silence-outside-clip-window and
  sample-accurate boundary rendering happen in the real-time callback via
  block/clip overlap math (ADR-013), but *which layer* owns that
  computation — inside `TrackPlayer`, or a new layer between `AudioEngine`
  and `TrackPlayer` — has not been finalized. This is exactly what the next
  Claude Code prompt (final implementation design) needs to settle.
- Where the `Clip` type itself is declared/owned (its own file vs. nested
  under `Track`) is recommended (own pure-data type, `std::optional<Clip>`
  on `Track` — ADR-011) but not yet written as actual code or a class
  declaration.
- Pan remains state-only (ADR-008) and is unrelated to Clip work, but is a
  standing gap worth keeping visible.

## Note on this session's tooling

`git status` / `git log` could not be run directly against the working
device shell during this documentation pass (the local command shell was
unavailable). The branch, tag, and history facts above were reconstructed
from `.git/HEAD`, `.git/logs/HEAD`, `.git/refs/**`, and `.git/packed-refs`
read directly, cross-checked against `CLAUDE.md`. Treat this file as
accurate as of that reconstruction, and re-run `git status` directly when
in doubt.
