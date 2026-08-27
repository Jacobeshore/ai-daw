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

## Known v0.0.6 Clip-boundary questions

Not yet resolved — surfaced here for design, not decided:

- Every track currently begins playback at project time 0. A Clip's
  project start time being non-zero means `AudioEngine` needs a notion of
  "silence until this clip's start time" for at least one track while
  others may already be playing — not designed yet.
- Project duration is currently `max(track durations)`, where a track's
  duration *is* its file's duration. With a Clip's own duration
  potentially shorter than its source file (via a source offset), duration
  computation needs to change from "file length" to "clip's placed
  duration" — not designed yet.
- Whether a Clip's project-time placement and source offset are handled
  inside `TrackPlayer` (which would gain new responsibilities beyond
  ADR-004's current scope) or in a new layer between `AudioEngine` and
  `TrackPlayer` — undecided.
- Whether `TrackPlayer`'s EOF-driven auto-stop behavior still applies
  correctly once "the end of playback" for a clip is `sourceOffset +
  duration` rather than the file's own end.
- ADR-010 proposes scoping v0.0.6 to one Clip per Track specifically to
  avoid answering "what happens with N clips on one track" — that question
  is deferred, not solved.
