# Architecture Decision Log

Lightweight ADR log for this project. Only decisions that are already
implemented, or explicitly approved by Jacob, are marked **Accepted**.
Decisions still being designed are marked **Proposed** and must not be
treated as final or as already implemented.

ADR-009 through ADR-014 (the v0.0.6 Clip/Region work) were implemented per
the approved final design and manually tested — single-track playback
parity, multitrack sync, shorter-track EOF silence, backward seek past
EOF, solo-in-place, mute/volume, add-track-blocked-while-playing, and the
bad-file/cancel path all passed — and are marked **Accepted** below. As of
this pass the changes are implemented and tested but not yet committed;
see [docs/STATUS.md](STATUS.md) for exactly where things stand.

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

**Status:** Accepted (v0.0.5) — narrow scope superseded by ADR-014 (v0.0.6)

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

**Status:** Accepted (v0.0.6, implemented and manually tested)

**Context:** Through v0.0.5, `Track` conflates two things: the mixer
channel (name, volume, pan, mute, solo) and the one audio file placed on
it, which always begins at project time 0 (an explicit v0.0.5 limitation —
"all audio sources still begin at project time 0"). An initial Claude Code
architecture analysis of `Track`, `TrackPlayer`, `AudioEngine`,
`WaveformDisplay`, `TimelineMapping`, and `MainComponent` proposed splitting
this; `daw-researcher` then surveyed Ableton Live, Logic Pro, Bitwig,
REAPER, FL Studio, and Pro Tools and confirmed mature DAWs consistently
make this same separation (see
[docs/research/daw-architecture.md](research/daw-architecture.md)).

**Decision (proposed):** Introduce a `Clip` — pure data, no playback
objects, no DSP, no UI — distinct from `Track`, with:
- `juce::Uuid id`
- `juce::File sourceFile`
- `double projectStartSeconds`
- `double sourceOffsetSeconds`
- `double durationSeconds`

`sourceFile` moves off `Track` entirely — it belongs to the audio placed on
a track, not to channel/mixer identity. `Track` retains only id, name,
volume, pan, muted, soloed.

**Why:** Keeps `Track` a stable, lightweight mixer-channel model (ADR-001)
as time-placement concerns grow; separating "channel" from "content in
time" matches how established DAWs structure this same distinction. A flat
`Clip` (rather than a more complex item/take split some DAWs use for
comping/alternate takes) is judged sufficient for this project's current
stage.

**Consequences:** `AudioEngine`/`TrackPlayer` will need to reason about a
clip's placement in project time and its offset into the source file, not
just "play this whole file starting at 0." Project duration generalizes
from `max(track file duration)` to `max(clip.projectStartSeconds +
clip.durationSeconds)`. Given global project time `P` and a clip with start
`S`, offset `O`, duration `D`: `P < S` → silence; `S <= P < S+D` → source
time `O + (P-S)`; `P >= S+D` → silence. `TimelineMapping` stays generic and
unchanged. `WaveformDisplay` will eventually need to draw the clip over
`[S, S+D]` in project time while rendering the underlying audio range
`[O, O+D]`; click-to-seek stays global-project-time seeking, unchanged.
Implemented in `Source/Clip.h` (plain struct) and `Source/Track.h`
(`std::optional<Clip>`) — see ADR-014 for how `TrackPlayer` realizes the
placement mapping.

---

## ADR-010 — v0.0.6 intentionally targets at most one playable Clip per Track

**Status:** Accepted (v0.0.6, implemented and manually tested)

**Context:** The full generality of multiple clips per track — dragging,
trimming, splitting, crossfades, snapping — is explicitly out of scope for
v0.0.6 per `CLAUDE.md`. Introducing that generality at the same time as the
Track/Clip split itself would combine two architectural changes into one
milestone. This scope was reviewed against the project's
incremental-development rule and confirmed as the current direction.

**Decision (proposed):** v0.0.6 introduces the `Clip` data model and wires
at most one playable Clip per `Track` into playback (source file, project
start time, source offset, duration) — no multi-clip arrangement. See
ADR-011 for how "at most one" is represented at the type level.

**Why:** Isolates "does the Track/Clip split work end-to-end" from "does
multi-clip arrangement work," so each can be validated on its own; keeps
the milestone's diff small, per the project's incremental-development
principle. `audio-dsp-researcher` separately confirmed one `TrackPlayer`
per `Track` remains the preferred incremental playback architecture while
this one-clip-per-track constraint holds.

**Consequences:** v0.0.6 will not support multiple clips on one track.
Moving, trimming, splitting, and additional clips are explicitly deferred
to later milestones, not designed now.

---

## ADR-011 — At most one Clip per Track is represented as zero-or-one, not a list

**Status:** Accepted (v0.0.6, implemented and manually tested)

**Context:** The initial Claude Code proposal suggested `std::vector<Clip>`
on `Track` while constraining v0.0.6 playback to a single clip. Reviewed
against ADR-010's explicit one-clip-per-track scope for this milestone.

**Decision (proposed):** Prefer a representation that enforces zero-or-one
Clip at the type level — e.g. `std::optional<Clip>` — rather than exposing
a vector-shaped API the engine cannot yet correctly support.

**Why:** A vector invites code (now or later, by accident) that assumes
multiple clips can be added and iterated, which v0.0.6's engine will not
correctly play back. `std::optional<Clip>` makes the current constraint
visible in the type itself instead of only in a comment or convention.

**Consequences:** Growing to multiple clips per track in a later milestone
will require changing this representation (e.g. to a vector) at that time —
an accepted, explicit cost of keeping v0.0.6 minimal.

---

## ADR-012 — Bounded source playback via AudioSubsectionReader

**Status:** Accepted (v0.0.6, implemented and manually tested)

**Context:** A Clip plays only `[sourceOffsetSeconds, sourceOffsetSeconds +
durationSeconds)` of its source file, not the whole file. `TrackPlayer`
today reads a whole file via `AudioFormatReaderSource` +
`AudioTransportSource` (ADR-004). `audio-dsp-researcher` identified
`juce::AudioSubsectionReader` as a JUCE-native primitive for a bounded
region of a source reader.

**Decision (proposed):** Chain `AudioFormatReader` → `AudioSubsectionReader`
→ `AudioFormatReaderSource` → `AudioTransportSource`, using
`AudioSubsectionReader` to represent the clip's source-offset/duration
window instead of hand-rolled trimming logic.

**Why:** Reuses an existing, JUCE-maintained primitive rather than
reimplementing bounded-region reads; keeps the rest of the existing
`TrackPlayer` chain (transport, gain) intact.

**Consequences:** Ownership/deletion flags through this longer chain need
explicit handling (as `TrackPlayer` already does for
`AudioFormatReaderSource` today), and the source file's native sample rate
must still reach `AudioTransportSource` for its resampling, unchanged from
current behavior. Implemented in `TrackPlayer::loadFile` exactly as
designed; for v0.0.6's always-full-file clips the subsection reader is a
transparent pass-through, confirmed via manual single-track playback
parity testing.

---

## ADR-013 — Clip project-time boundaries are computed as block/clip sample overlap, in the real-time callback, without control-thread operations

**Status:** Accepted (v0.0.6, implemented and manually tested)

**Context:** JUCE's `AudioTransportSource` has no concept of the DAW's
global project timeline (ADR-002), so a Clip's silence-before-start and
silence-after-end behavior has to be computed above it, every audio
callback, without violating the project's existing real-time-safety rule
(ADR-006: no allocation, file I/O, locking, UI mutation, or control-thread
calls inside `getNextAudioBlock`). `audio-dsp-researcher` specifically flagged
`AudioTransportSource::start()`/`stop()`, file I/O, allocation, UI mutation,
`ChangeBroadcaster`/control-thread cleanup, and playback-object
creation/destruction as prohibited from inside this real-time path — those
remain message/control-thread-only, exactly as today.

**Decision (proposed):** For each output block
`[blockStartProjectSample, blockEndProjectSample)` and each clip's window
`[clipStartProjectSample, clipEndProjectSample)`, compute
`overlapStart = max(blockStart, clipStart)` and
`overlapEnd = min(blockEnd, clipEnd)`. No overlap renders silence; a
partial or full overlap renders only that overlapping portion of the
destination block, using `AudioSourceChannelInfo`'s `startSample`/
`numSamples` to address the existing buffer rather than allocating a
temporary one. Clip boundaries are not quantized to whole audio buffers.

**Why:** Keeps clip start/end sample-accurate while staying entirely within
the real-time-safety constraints this project already enforces elsewhere
(ADR-006).

**Consequences:** Clip data itself stays in human/project-facing double
seconds (`projectStartSeconds`, `sourceOffsetSeconds`, `durationSeconds`,
per ADR-009); the real-time path converts project-side values to
project/output-device samples and source-side values to source-file
samples via the file's native sample rate, mirroring the project's existing
sample-based/seconds-based split (ADR-005) rather than conflating the two
time domains. This overlap computation lives inside `TrackPlayer` itself,
not a new layer — see ADR-014 for that decision and its rationale.

---

## ADR-014 — TrackPlayer owns single-clip playback and project-time placement, superseding ADR-004's narrow scope

**Status:** Accepted (v0.0.6, implemented and manually tested)

**Context:** ADR-004 scoped `TrackPlayer` to "does not know about the
shared project timeline... gain only," written alongside v0.0.5's explicit
limitation that all audio sources begin at project time 0. v0.0.6 exists
specifically to remove that limitation, which raised an open question:
should the new placement/overlap logic (ADR-013) live inside `TrackPlayer`,
or in a new `AudioSource`-shaped layer between `AudioEngine` and
`TrackPlayer`?

**Decision:** `TrackPlayer` gains the placement responsibility directly —
it holds the clip's project-time window, builds the bounded-source chain
(ADR-012), and performs the block/clip overlap render (ADR-013) itself. No
new layer is introduced. `TrackPlayer` becomes, in effect, "the playback of
one Clip" rather than "the playback of one Track's whole file," while
remaining one-per-Track (ADR-010, ADR-011).

**Why:** For v0.0.6 the mapping Track : Clip : TrackPlayer is exactly
1 : 1 : 1. A separate layer between `AudioEngine` and `TrackPlayer` would
have no independent lifetime or multiplicity of its own — every instance
would own exactly one `TrackPlayer` and be owned by exactly one slot in
`AudioEngine`. That is the speculative abstraction `CLAUDE.md`'s
development philosophy rules out ("do not create speculative abstractions
for features that do not exist yet," "do not silently introduce... a new
architectural layer"). ADR-004's "find another home for per-track DSP"
consequence is about inserting *processing* into the signal path; clip
placement inserts nothing — it decides whether/where the transport's
existing output lands in the current block, which is a natural extension
of what `TrackPlayer::setPosition` already does. The one new coupling this
requires — `TrackPlayer` reading `AudioEngine`'s existing
`projectPositionSamples` atomic via a read-only pointer handed in at
construction — reuses the one sanctioned audio-thread/message-thread
channel (ADR-005) rather than inventing a new one.

**Consequences:** ADR-004 remains historically accurate for what shipped
in v0.0.5, but its "gain only / no project timeline" scope no longer holds
as of v0.0.6 — see ADR-004's status line. When multiple clips per track
arrive in a later milestone, the likely refactor is a per-`Track` source
owning multiple bounded readers and doing the overlap test per clip; at
that point a dedicated layer would be justified by real (not speculative)
multiplicity. That refactor is not designed now.
