# Status

Current-state dashboard. This file describes **now** — for history see
[ROADMAP.md](ROADMAP.md), for the "why" behind current structure see
[DECISIONS.md](DECISIONS.md).

> Branch/commit facts below were reconstructed by reading `.git/HEAD`,
> `.git/logs/HEAD`, and `.git/refs/**` directly (the local command shell
> was unavailable for a plain `git status`/`git log` this pass). Re-verify
> with `git status`/`git log` directly before treating this as
> authoritative on any future date.

## Snapshot

| | |
|---|---|
| Latest stable tag | `v0.0.5` |
| Current branch | `feature/v0.0.6-clip-model` |
| Current milestone | v0.0.6 — Clip / Region Model |
| Current milestone phase | Implemented and manually tested; not yet committed |
| Most recently completed milestone | v0.0.5 — Multitrack Playback Foundation |
| Next action | Commit the v0.0.6 implementation, then walk the Git lifecycle (push feature branch → merge to main → build/test main → tag `v0.0.6` → push → delete feature branch) |
| Implementation status | `Source/Clip.h` (new) plus changes to `Track`, `TrackPlayer`, `AudioEngine`, `MainComponent` are present in the working tree on `feature/v0.0.6-clip-model`, matching the approved final design (ADR-009 through ADR-014). Not yet committed |
| Build/test status | Build succeeded (clean compile + link). Full manual test checklist (single-track playback parity, multitrack sync, shorter-track EOF silence, backward seek past EOF, solo-in-place, mute/volume, add-track-blocked-while-playing, bad-file/cancel path) — all 8 items passed |

## Where things stand

`feature/v0.0.6-clip-model` currently has two commits ahead of the point
where it diverged from `main`: "Add project command center workflow" and
"Reconcile v0.0.6 design research" — both documentation-only. The v0.0.6
Clip implementation itself is a further, uncommitted change on top of that:
`Source/Clip.h` is new; `Track.h/.cpp`, `TrackPlayer.h/.cpp`,
`AudioEngine.h/.cpp`, and `MainComponent.cpp` are modified per the approved
design. `CMakeLists.txt` is untouched (`Clip` is header-only).

Design, implementation, build, and manual testing are all complete for this
milestone. ADR-009 through ADR-014 in [DECISIONS.md](DECISIONS.md) are
**Accepted**. [ARCHITECTURE.md](ARCHITECTURE.md) now documents the Clip
model as implemented (not proposed). What's left is entirely Git
housekeeping: commit the implementation, then the normal feature-branch →
main → tag lifecycle from [WORKFLOW.md](WORKFLOW.md)/
[COMMAND_CENTER.md](COMMAND_CENTER.md) — none of which has happened yet.

## Unresolved architectural questions (v0.0.6)

None outstanding for this milestone's scope. The one open question from
the previous phase (which layer owns the block/clip overlap computation)
was resolved as ADR-014: inside `TrackPlayer`, not a new layer.

Standing items, unrelated to v0.0.6's completion:

- Pan remains state-only (ADR-008) — a known, intentional gap, not
  scheduled to a milestone.
- Multiple clips per track, clip dragging/trimming/splitting, and
  everything else on `CLAUDE.md`'s v0.0.6 out-of-scope list remain
  undesigned, per [ARCHITECTURE.md's Proposed / Under Design section](ARCHITECTURE.md#proposed--under-design).
