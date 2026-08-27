# Architecture Decision Log

Lightweight ADR log for this project. Only decisions that are already
implemented, or explicitly approved by Jacob, are marked **Accepted**.
Decisions still being designed for v0.0.6 are marked **Proposed** and must
not be treated as final or as already implemented.

---

## ADR-001 — Track remains a pure data model

**Status:** Accepted (v0.0.3)

**Context:** The project needs a stable representation of a track's
identity and mix state (id, name, source file, volume, pan, mute, solo)
that other layers (UI, audio engine) can reference without becoming
entangled with each other.

**Decision:** `Track` holds only identity and mix state. It contains no
audio playback code and no UI/JUCE-component code.

**Why:** Keeps data models, UI, playback, and DSP separated (project
principle). Lets `MainComponent` coordinate `Track`, `TrackComponent`, and
`AudioEngine` independently instead of any one of them depending on the
others' internals.

**Consequences:** `Track` alone cannot play audio or render anything;
`MainComponent` is responsible for keeping `TrackComponent`'s displayed
state and `AudioEngine`'s playback state in sync with `Track`'s stored
state whenever either changes.

---

## ADR-002 — One global project transport

**Status:** Accepted (v0.0.5)

**Context:** Once a project can hold multiple tracks of different
durations, a naive per-track transport is wrong: JUCE's
`AudioTransportSource` auto-stops at *its own* end-of-file, which would
silently end the project when the shortest track finishes.

**Decision:** `AudioEngine` owns one shared Play/Stop/position/duration
state (project transport), independent of and authoritative over any
individual `TrackPlayer`'s own transport.

**Why:** The project must keep playing (and every playhead must keep
moving) until the *longest* loaded track ends, not the shortest.

**Consequences:** `AudioEngine` must recompute project duration as the max
of all track durations whenever a track loads, and must never derive
"is the project playing" from any single `TrackPlayer`.

---

## ADR-003 — MixerAudioSource sums per-track TrackPlayers

**Status:** Accepted (v0.0.5)

**Context:** JUCE's `AudioAppComponent` expects one audio source producing
the final output; the project needs to combine an arbitrary number of
independent per-track sources into that one stream.

**Decision:** `AudioEngine` owns a `juce::MixerAudioSource`. Each
`TrackPlayer` is registered with `addInputSource(ptr, /*deleteWhenRemoved=*/
false)`; `AudioEngine`'s own `trackPlayers` vector retains real ownership.

**Why:** Standard JUCE idiom for summing sources; avoids a `TrackPlayer`
ever being owned by two things (the mixer and the vector) at once.

**Consequences:** `AudioEngine`'s destructor must call
`mixer.removeAllInputs()` before `trackPlayers` is destroyed, so the mixer
never briefly holds a dangling pointer during teardown.

---

## ADR-004 — TrackPlayer is the per-track playback layer

**Status:** Accepted (v0.0.5)

**Context:** Each track needs its own file-reader-plus-transport chain that
can be plugged into the mixer as one `AudioSource`.

**Decision:** `TrackPlayer` wraps a `juce::AudioFormatReaderSource` and a
`juce::AudioTransportSource`, exposes `play`/`stop`/`setPosition`/
`setGain`/`getDuration` keyed by the track's id, and contains no mixing,
panning, or effects logic — gain only.

**Why:** Keeps mixing and shared-timeline concerns entirely inside
`AudioEngine`; keeps `TrackPlayer` small and single-purpose.

**Consequences:** Anything beyond per-track gain (panning, effects,
per-track DSP) needs a home that isn't `TrackPlayer` as it stands today —
not yet decided.

---

## ADR-005 — Global project position is sample-based and atomic

**Status:** Accepted (v0.0.5)

**Context:** Project position/duration/playing-state are written from the
audio callback and from the message thread, and read from both.

**Decision:** Store them as `std::atomic<int64_t>` sample counts
(`projectPositionSamples`, `projectDurationSamples`) and
`std::atomic<bool>` (`projectPlaying`); convert to/from seconds via the
device sample rate only at the public API boundary.

**Why:** Lock-free, allocation-free cross-thread communication safe to
touch from `getNextAudioBlock`; sample counts avoid the drift that
repeated floating-point accumulation would introduce over a long playback.

**Consequences:** The double-seconds getters/setters on `AudioEngine` are
the only place seconds↔samples conversion happens; internal state is
always samples.

---

## ADR-006 — Real-time callback does not perform transport cleanup

**Status:** Accepted (v0.0.5)

**Context:** When the project reaches its end, something must flip state
so the UI reflects "stopped" and a subsequent Play restarts from 0.

**Decision:** `AudioEngine::getNextAudioBlock` only updates the atomics
(clamp position to duration, set `projectPlaying = false`) at end-of-project.
It never calls `TrackPlayer::stop()` or performs any other cleanup itself.

**Why:** No JUCE control-thread call, allocation, or non-trivial work
belongs inside the audio callback, regardless of how safe it looks in the
moment.

**Consequences:** There is a small window (up to one message-thread timer
tick, ~33ms at the current 30Hz) between the project actually ending and
the UI/transport buttons reflecting that. Accepted as consistent with the
project's real-time-safety principle.

---

## ADR-007 — Shared project timeline drives all waveform playheads

**Status:** Accepted (v0.0.5)

**Context:** With tracks of different lengths, every row's waveform needs a
consistent notion of "where is now" and "how much width is one second,"
even though each row's own audio may be shorter than the project.

**Decision:** Every `WaveformDisplay` is given the same shared
`projectDurationSeconds` in addition to its own row's audio duration.
`TimelineMapping::secondsToX`/`xToSeconds` — pure, stateless functions —
are the single conversion used identically by every row, for both waveform
width and playhead/seek x-coordinate.

**Why:** Guarantees a given x-coordinate means the same project time in
every row, and that a track shorter than the project occupies only the
correct fraction of its row's width.

**Consequences:** `MainComponent` must call
`refreshAllWaveformProjectDurations()` any time project duration could
change (e.g. a new track loads).

---

## ADR-008 — Pan remains state-only through v0.0.5

**Status:** Accepted (v0.0.4, carried through v0.0.5)

**Context:** `Track` stores a pan value (since v0.0.3) and
`TrackComponent` exposes a pan slider (since v0.0.4).

**Decision:** Pan is stored and displayed but not wired into
`AudioEngine`/`TrackPlayer`'s audio path.

**Why:** v0.0.4 and v0.0.5 scoped real playback wiring to volume, mute, and
solo; a panning implementation (algorithm choice, stereo-output handling)
was explicitly deferred rather than rushed in alongside those milestones.

**Consequences:** The pan slider currently has no audible effect. This is a
known, intentional gap, not a bug — and is not yet scheduled to a specific
milestone.

---

## ADR-009 — Clip is conceptually distinct from Track

**Status:** Proposed (v0.0.6 design)

**Context:** Through v0.0.5, `Track` conflates two things: the mixer
channel (name, volume, pan, mute, solo) and the one audio file placed on
it, which always begins at project time 0 (an explicit v0.0.5 limitation —
"all audio sources still begin at project time 0").

**Decision (proposed):** Introduce a `Clip` (or Region) concept, distinct
from `Track`, with its own source file, project start time, source offset,
and duration — audio placed *onto* a track, rather than fields added
directly to `Track`.

**Why:** Keeps `Track` a stable, lightweight mixer-channel model (ADR-001)
as time-placement concerns grow; separating "channel" from "content in
time" matches how established DAWs structure this same distinction (see
[docs/research/daw-architecture.md](research/daw-architecture.md)).

**Consequences:** `AudioEngine`/`TrackPlayer` will need to reason about a
clip's placement in project time and its offset into the source file, not
just "play this whole file starting at 0." No implementation has been
designed yet.

---

## ADR-010 — v0.0.6 intentionally targets at most one playable Clip per Track

**Status:** Proposed (v0.0.6 design)

**Context:** The full generality of multiple clips per track — dragging,
trimming, splitting, crossfades, snapping — is explicitly out of scope for
v0.0.6 per `CLAUDE.md`. Introducing that generality at the same time as the
Track/Clip split itself would combine two architectural changes into one
milestone.

**Decision (proposed):** v0.0.6 introduces the `Clip` data model and wires
at most one playable Clip per `Track` into playback (source file, project
start time, source offset, duration) — no multi-clip arrangement.

**Why:** Isolates "does the Track/Clip split work end-to-end" from "does
multi-clip arrangement work," so each can be validated on its own; keeps
the milestone's diff small, per the project's incremental-development
principle.

**Consequences:** v0.0.6 will not support multiple clips on one track,
clips that leave a gap before their start time, or (pending further design)
clips that don't begin at project time 0 without changes to
`AudioEngine`'s duration/EOF logic. These are open questions tracked in
[docs/research/audio-dsp.md](research/audio-dsp.md), not yet resolved.
