# Research: Audio / DSP Engineering Constraints

Concise, persistent engineering constraints relevant to this project — not
a chat log. Owner: `audio-dsp-researcher` agent
(`.claude/agents/audio-dsp-researcher.md`). Read-only research; does not
itself decide this project's architecture — see [DECISIONS.md](../DECISIONS.md)
for what's actually been decided, and [ARCHITECTURE.md](../ARCHITECTURE.md)
for how these constraints are currently applied.

## Real-time safety

No file I/O, heap allocation, locking, logging, or UI mutation happens
inside an audio callback (`AudioEngine::getNextAudioBlock`,
`TrackPlayer::getNextAudioBlock`, or anything they call). Cross-thread
communication between the audio callback and the message thread is limited
to plain atomics (see below) and JUCE APIs documented as safe to call from
another thread (e.g. `AudioTransportSource::setGain`). This is enforced
today at every point the audio thread touches shared state — see ADR-006
for the specific EOF-handling case this constraint drove.

Track loading (`AudioEngine::loadTrack`) is real work — it allocates an
`AudioFormatReaderSource`, calls `AudioTransportSource::setSource` — and is
therefore only permitted while the project transport is stopped; it is
rejected outright (not queued) if called while playing.

## Global sample clock

Project position and duration are stored as `std::atomic<int64_t>` sample
counts, not seconds, converted to/from seconds only via `deviceSampleRate`
at the public `AudioEngine` API boundary (ADR-005). Sample counts avoid the
drift that repeated floating-point time accumulation would introduce over a
long playback, and integer atomics are the simplest thing that's provably
safe to touch from both the audio callback and the message thread without
locks.

## MixerAudioSource ownership

`juce::MixerAudioSource::addInputSource` takes a `deleteWhenRemoved` flag.
This project always passes `false` and keeps real ownership of every
`TrackPlayer` in `AudioEngine::trackPlayers` (a
`std::vector<std::unique_ptr<TrackPlayer>>`) — see ADR-003. Consequence
enforced in `AudioEngine`'s destructor: `mixer.removeAllInputs()` must run
*before* `trackPlayers` is destroyed, or the mixer would briefly hold
pointers to already-destroyed `TrackPlayer`s during teardown.

## TrackPlayer role

`TrackPlayer` is deliberately narrow: one `AudioFormatReaderSource` plus one
`AudioTransportSource`, exposing play/stop/position/gain/duration. It does
not know about other tracks, the shared project timeline, or mixing — that
is `AudioEngine`'s job. This narrow scope is what ADR-004 formalizes, and
is also why a v0.0.6 Clip (which needs project-time placement and a source
offset) raises the open question below of whether that logic belongs
*inside* `TrackPlayer` or in a layer above it.

## EOF / seek behavior

Two distinct end-of-file behaviors coexist by design:

- Each `TrackPlayer`'s own `AudioTransportSource` auto-stops when *it*
  reaches the end of *its* file — this is JUCE's built-in behavior and is
  not fought against.
- The *project* transport (`AudioEngine`) does not treat any single
  track's EOF as project EOF; it keeps running until
  `projectPositionSamples` reaches `projectDurationSamples` (the max of all
  track durations), per ADR-002.

Seeking backward past a point where a shorter track had already auto-stopped
works because `AudioEngine::setProjectPosition` repositions every
`TrackPlayer` and, if the project is playing, re-issues `play()` to each —
a no-op if already playing, but exactly what makes an auto-stopped track
audible again.

## Sample-rate concerns

`AudioTransportSource::setSource` is given the source file's own sample
rate, so `AudioTransportSource` handles resampling to the device rate
itself; `TrackPlayer` does not implement resampling. `AudioEngine`'s
`deviceSampleRate` is set once, in `prepareToPlay`, and treated as
effectively audio-thread-sequenced (set before playback begins, not
concurrently mutated during playback).

## v0.0.6 Clip boundaries — research complete

The questions this section previously left open have been researched by
`audio-dsp-researcher` and reconciled into the recommended direction below
(ADR-011 through ADR-013). None of it is implemented — this is still
research/recommendation, pending a concrete implementation design and
Jacob's approval.

**Bounded source playback.** `juce::AudioSubsectionReader` is a JUCE-native
way to represent a bounded portion of a source file —
`[sourceOffsetSeconds, sourceOffsetSeconds + durationSeconds)` — without
hand-rolled trimming:

```
AudioFormatReader → AudioSubsectionReader → AudioFormatReaderSource → AudioTransportSource
```

This extends `TrackPlayer`'s existing reader/transport chain rather than
replacing it. Ownership/deletion flags through the longer chain need
explicit handling, same as `TrackPlayer` already does today, and the
source file's native sample rate must still reach `AudioTransportSource`
for resampling — unchanged from current behavior.

**Project-time placement.** `AudioTransportSource` has no concept of the
project timeline, so placement logic lives above it. For global project
time `P` and a clip with project start `S`, source offset `O`, and
duration `D`:

```
P <  S        →  silence
S <= P < S+D  →  source time = O + (P - S)
P >= S+D      →  silence
```

Project duration generalizes from `max(track file duration)` to
`max(clip.projectStartSeconds + clip.durationSeconds)`.

**Real-time safety for Clip boundaries.** The following must NOT be
introduced as Clip-boundary operations from inside the real-time audio
callback — all remain message/control-thread-only, exactly as the
project's existing real-time rule already requires (ADR-006):

- `AudioTransportSource::start()` / `stop()`
- file I/O
- allocations
- UI mutation
- `ChangeBroadcaster` / control-thread cleanup
- playback-object creation/destruction

The audio callback should only determine whether/how much of the current
output block intersects a clip's active project-time window, and render or
clear accordingly — no state transitions, no object lifecycle changes.

**Sample-accurate boundary rendering.** Clip start/end should not be
quantized to whole audio buffers. For an output block
`[blockStartProjectSample, blockEndProjectSample)` and a clip's window
`[clipStartProjectSample, clipEndProjectSample)`:

```
overlapStart = max(blockStart, clipStart)
overlapEnd   = min(blockEnd, clipEnd)
```

No overlap renders silence; a partial or full overlap renders only that
overlapping portion of the destination block. The final implementation
design still needs to specify exactly how `AudioSourceChannelInfo`'s
`startSample` and `numSamples` are used to address the existing buffer
without allocating a temporary one.

**Time domains.** Clip data stays in human/project-facing double seconds
(`projectStartSeconds`, `sourceOffsetSeconds`, `durationSeconds`).
Playback converts `projectStartSeconds`/`durationSeconds` to project/
output-device samples, and `sourceOffsetSeconds`/source duration to
source-file samples via the file's native sample rate — mirroring the
project's existing sample-based/seconds-based split (ADR-005) rather than
conflating the two domains. The project already has multiple time domains
in play; this must not blur them together.

**TrackPlayer cardinality.** One `TrackPlayer` per `Track` remains the
preferred incremental architecture while v0.0.6 supports at most one Clip
per Track (ADR-010, ADR-011).

## Still unresolved — for final implementation design

- Whether the block/clip overlap computation above lives inside
  `TrackPlayer` itself (which would gain responsibilities beyond ADR-004's
  current narrow scope), or in a new layer between `AudioEngine` and
  `TrackPlayer`. This is the one architectural question research left
  open, and it is what the next Claude Code prompt (final implementation
  design) needs to settle before any code is written.
