# Research: DAW Architecture

Concise, persistent conclusions relevant to this project — not a chat log.
Owner: `daw-researcher` agent (`.claude/agents/daw-researcher.md`).
Read-only research; does not itself decide this project's architecture —
see [DECISIONS.md](../DECISIONS.md) for what's actually been decided.

## Global transport

Established practice across mainstream DAWs: playback position, play/stop
state, and overall duration are properties of the *project/session*, not of
any single track. A track finishing its own audio does not stop the
transport — the session keeps running until every track (or the explicit
end of the arrangement) is done.

This project's own global project transport (`AudioEngine`'s atomic
position/duration/playing state, ADR-002) is this same pattern, arrived at
directly from the concrete problem of tracks with different durations
(v0.0.5).

## Track vs. Clip distinction

Established practice: a **track** is a mixer channel — name, volume, pan,
mute, solo, routing — and is largely fixed for the life of a project. The
audio actually heard is placed onto that track as one or more **clips** (or
**regions**), each with its own position in time, source material, and
duration. A track can be empty, have one clip, or have many; the track
itself doesn't change shape depending on how much audio is on it.

This project's own `Track` (ADR-001) is already scoped as a pure
mixer-channel data model with no audio-content fields, which is what makes
introducing a separate `Clip` concept (ADR-009, proposed for v0.0.6) an
additive change rather than a rework of `Track` itself.

## Shared timeline

Every track/clip in a session is positioned against one shared timeline
(measured in time or, in many DAWs, musical bars/beats at a given tempo).
A given point on that timeline means the same moment for every track
simultaneously.

This project implements the time-based half of that today:
`TimelineMapping` (pure, stateless) is the single conversion every
`WaveformDisplay` row uses to turn project-timeline seconds into pixel
position and back (ADR-007) — the same shared-timeline principle, scoped to
what v0.0.1–v0.0.5 actually need (no tempo/bars concept exists yet, and
none is implied by v0.0.6).

## Solo-In-Place

Established practice, and the specific solo behavior this project
implements (v0.0.5): soloing one or more tracks silences every
*non-soloed* track while the soloed track(s) continue playing normally
(including their own mute state) — as opposed to "solo-exclusive" variants
found in some tools that alter routing rather than simply gating audibility.
This project's `MainComponent::recomputeAllTrackGains` implements exactly
this: if any track is soloed, only soloed-and-unmuted tracks produce audio;
otherwise, unmuted tracks produce audio at their stored volume.

## Minimal Clip concepts

The minimum a Clip/Region typically needs to be useful, and what
`CLAUDE.md`'s v0.0.6 goal already names:

- a source file
- a project start time (where the clip begins on the shared timeline)
- a source offset (where playback starts *within* that source file)
- a duration

This is the same minimal set referenced in ADR-009. Established DAWs build
substantially more on top of this (trimming, splitting, fades, looping,
warping) — all explicitly out of scope for v0.0.6 per `CLAUDE.md` and
[ROADMAP.md](../ROADMAP.md).

## v0.0.6 terminology and scope (research complete)

A survey across Ableton Live, Logic Pro, Bitwig, REAPER, FL Studio, and Pro
Tools, done specifically to inform the v0.0.6 Clip design, concluded:

- A flat `Clip` object (the four fields above) is appropriate for this
  project's current stage — no need for the more complex item/take split
  some DAWs use for comping and alternate takes; that's unnecessary now
  and can be added later without being designed in now.
- "Clip" is the preferred code terminology for this project going forward.
- A Clip **references** a source file; it is not the source file itself —
  the same file can in principle back more than one clip (across tracks or,
  later, on the same track), even though v0.0.6 itself only wires up one
  clip per track (ADR-010, ADR-011).
- Moving, trimming, splitting, and multiple clips per track are all
  additions that fit on top of this flat model later, without requiring it
  to be redesigned now.

This conclusion feeds directly into ADR-009 (Clip is pure data, distinct
from Track) and ADR-010/ADR-011 (at most one Clip per Track for v0.0.6,
represented as zero-or-one rather than a list).

## Open / not yet researched

- No cross-DAW comparison of *specific* mechanisms (e.g. exact
  session-view vs. arrangement-view tradeoffs) has been requested or
  produced yet for this project; if v0.0.6 design needs that level of
  detail, task the `daw-researcher` agent explicitly.
