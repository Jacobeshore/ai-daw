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
| Current milestone phase | Pre-implementation design (architecture not yet approved) |
| Most recently completed milestone | v0.0.5 — Multitrack Playback Foundation |
| Next action | Lead Architect proposes a Clip/Region design for v0.0.6; research agents advise as needed; Jacob approves before implementation begins |
| Implementation status | No v0.0.6 source changes yet — `feature/v0.0.6-clip-model` was branched from `main` and has no commits beyond the v0.0.5 merge |
| Build/test status | Not verified during this documentation session (per task scope: no build performed). Last known-good state is the `v0.0.5` tag |

## Where things stand

`main` and `feature/v0.0.6-clip-model` currently point at the same commit —
the branch exists but no v0.0.6 work has been committed to it. `Source/`
contains only the v0.0.5 implementation (`AudioEngine`, `TrackPlayer`,
`Track`, `TrackComponent`, `WaveformDisplay`, `TimelineMapping`,
`MainComponent`, `Main`); there is no `Clip` type yet anywhere in the tree.

This session's task is documentation and project-organization infrastructure
only (this `docs/` tree). No C++ source, `CMakeLists.txt`, or build output
was touched, per instruction.

## Unresolved architectural questions (v0.0.6)

These are open going into v0.0.6 design and are tracked in more detail in
[docs/research/audio-dsp.md](research/audio-dsp.md):

- Every audio source currently begins playback at project time 0 (explicit
  v0.0.5 limitation). A Clip's whole point is a non-zero **project start
  time** — how does that interact with `AudioEngine`'s project-duration and
  EOF logic, which today assume a track's file duration *is* its playable
  span?
- `TrackPlayer` currently plays a whole file via `AudioTransportSource`. A
  Clip adds a **source offset** and **duration** independent of the file's
  own length — does that live inside `TrackPlayer`, or a layer above it?
- ADR-010 (proposed) scopes v0.0.6 to at most one playable Clip per Track.
  Confirming that scope, and where the Clip type itself should live
  (alongside `Track`, or as its own model owned by `Track`), is still
  undecided.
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
