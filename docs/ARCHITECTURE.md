# Architecture

This document describes the architecture **as implemented as of the latest
completed milestone (v0.0.5 — Multitrack Playback Foundation)**. For the
proposed v0.0.6 Clip model, which is *not* implemented, see
[Proposed / Under Design](#proposed--under-design) at the end of this file.

## Component overview

```
MainComponent (JUCE AudioAppComponent, message thread)
 │
 ├─ owns: AudioEngine engine
 │
 ├─ owns: juce::OwnedArray<TrackRow> tracks
 │         (TrackRow is a private struct nested in MainComponent)
 │         each TrackRow owns:
 │           ├─ Track               track            (pure data model)
 │           ├─ TrackComponent      trackComponent   (UI: name/volume/pan/mute/solo)
 │           └─ WaveformDisplay     waveformDisplay  (UI: waveform + playhead + seek)
 │
 └─ owns: transport buttons, position label, FileChooser
```

`MainComponent` is the sole coordinator. `Track`, `TrackComponent`, and
`WaveformDisplay` never talk to each other or to `AudioEngine` directly —
`MainComponent` reads/writes `Track` state, pushes it into
`TrackComponent`/`WaveformDisplay` via setters, and wires their callbacks
(`onVolumeChanged`, `onPanChanged`, `onMuteToggled`, `onSoloToggled`,
`onSeek`) back into `AudioEngine` calls and `Track` state updates. Every
callback captures the `Track`'s stable `juce::Uuid`, not a row pointer or
index, and re-resolves the row via `findRowById` at call time — indices are
never assumed stable and `OwnedArray` never relocates existing `TrackRow`s.

```
AudioEngine (owned by MainComponent, juce::AudioSource)
 │
 ├─ owns: juce::AudioFormatManager formatManager
 ├─ owns: juce::MixerAudioSource   mixer
 │         (sums all TrackPlayer outputs into one stereo stream)
 │
 ├─ owns: std::vector<std::unique_ptr<TrackPlayer>> trackPlayers
 │         each added to `mixer` via addInputSource(ptr, /*deleteWhenRemoved=*/false)
 │         — AudioEngine, not the mixer, owns TrackPlayer lifetime
 │
 └─ owns: the global project transport
           std::atomic<int64_t> projectPositionSamples
           std::atomic<int64_t> projectDurationSamples
           std::atomic<bool>    projectPlaying
```

```
TrackPlayer (one per Track, juce::AudioSource, registered with the mixer)
 │
 ├─ owns: std::unique_ptr<juce::AudioFormatReaderSource> readerSource
 └─ owns: juce::AudioTransportSource transportSource
           (per-track gain lives here; transport start/stop lives here)
```

`TrackPlayer` is a thin per-track playback chain: one file, read through a
transport, exposed as an `AudioSource` the mixer can pull from. It knows
nothing about the shared project timeline, other tracks, or mixing — gain
only. `AudioEngine` is the only thing that knows about the *set* of tracks
and the *shared* timeline.

`Track` is a pure data model (id, name, source file, volume, pan, mute,
solo) with no audio or UI code in it at all — see ADR-001.

`TimelineMapping` (header-only, stateless) provides the one conversion every
`WaveformDisplay` row uses identically: project-timeline seconds ↔
horizontal pixel position, so a given x-coordinate means the same project
time in every row regardless of that row's own audio duration.

## Global project transport

Introduced in v0.0.5 (ADR-002) because a per-track `AudioTransportSource`
auto-stops at *its own* end-of-file, which is wrong once tracks can have
different durations — a project with a 20s and a 60s track must keep
playing (and keep every playhead moving) until the 60s track ends, not stop
at 20s.

`AudioEngine` therefore owns transport state that is authoritative
regardless of what any individual `TrackPlayer`'s own transport thinks:

- `projectPositionSamples` — advanced every audio callback while playing;
  set directly on seek.
- `projectDurationSamples` — recomputed as the max of all loaded tracks'
  durations, on every `loadTrack` and in `prepareToPlay`.
- `projectPlaying` — set on `play()`/`stop()`; cleared by the audio callback
  itself when position reaches duration.

All three are stored as sample counts (not seconds) specifically so the
audio callback can update them with plain atomic integer operations — see
[Real-time audio thread vs. message thread](#real-time-audio-thread-vs-message-thread).

On seek (`setProjectPosition`), every `TrackPlayer` is repositioned, and —
if the project is currently playing — every `TrackPlayer` is re-issued
`play()` (a no-op if already playing). This is what makes a track that
previously auto-stopped at its own EOF audible again after seeking
backward past that point.

## Real-time audio thread vs. message thread

```
                 ┌────────────────────────────────────────────┐
   AUDIO THREAD  │  device callback                            │
   (real-time)   │   → MainComponent::getNextAudioBlock         │
                 │      → AudioEngine::getNextAudioBlock         │
                 │         → MixerAudioSource::getNextAudioBlock  │
                 │            → TrackPlayer::getNextAudioBlock[i]  │
                 │               → AudioTransportSource::getNextAudioBlock
                 │         → projectPositionSamples.fetch_add(...)   (atomic only)
                 │         → on reaching duration: store position,   (atomic only)
                 │           store projectPlaying=false — NO transport
                 │           stop() calls, no allocation, no UI touched here
                 └────────────────────────────────────────────┘
                                     ▲  writes/reads only std::atomic<...>
                                     │  (position, duration, playing)
                                     ▼
                 ┌────────────────────────────────────────────┐
   MESSAGE       │  juce::Timer (30 Hz, MainComponent)          │
   THREAD        │   → updateTransportButtons()                  │
                 │   → engine.getProjectPosition()/Duration()/     │
                 │     isProjectPlaying()  (atomic reads)            │
                 │   → WaveformDisplay::setPlayheadPosition(...) per row
                 │   → positionLabel text update                      │
                 │                                                    │
                 │  UI callbacks (button clicks, slider drags, file    │
                 │  chooser result, waveform click-to-seek)             │
                 │   → engine.play() / engine.stop() /                  │
                 │     engine.setProjectPosition(...) /                  │
                 │     engine.setTrackGain(...) / engine.loadTrack(...)   │
                 └────────────────────────────────────────────┘
```

The only things that cross the boundary are the three atomics on
`AudioEngine` (`projectPositionSamples`, `projectDurationSamples`,
`projectPlaying`) plus per-`TrackPlayer` gain (`AudioTransportSource::
setGain`, which JUCE documents as safe to call from another thread). No
file I/O, allocation, locking, or UI mutation happens inside
`getNextAudioBlock` at any level of this call stack (ADR-006). Track
loading (`AudioEngine::loadTrack`) is only permitted while the project
transport is stopped, and is rejected outright — not queued — while
playing, precisely because it allocates and touches non-real-time-safe
JUCE objects (`AudioFormatReaderSource`, `AudioTransportSource::setSource`).

## Ownership summary

- `MainComponent` owns `AudioEngine` and every `TrackRow` (and therefore
  every `Track`, `TrackComponent`, `WaveformDisplay`).
- `AudioEngine` owns `MixerAudioSource` and every `TrackPlayer` (via
  `trackPlayers`); it hands the mixer a raw, non-owning pointer to each
  (`deleteWhenRemoved = false`) and must call `mixer.removeAllInputs()`
  before its own `trackPlayers` vector is destroyed, so the mixer never
  holds a dangling pointer during teardown.
- `TrackPlayer` owns its `AudioFormatReaderSource` and
  `AudioTransportSource`.
- Nothing outside `AudioEngine` holds a `TrackPlayer*`; everything outside
  addresses tracks by their stable `juce::Uuid`.

## Proposed / Under Design

**Nothing below this line is implemented.** It describes the direction
being explored for v0.0.6 and must not be read as current behavior.

Today, a `Track` conflates "the mixer channel" (name, volume, pan, mute,
solo — ADR-001) with "the one audio file placed on it," and every loaded
file begins playback at project time 0 (an explicit, named limitation of
v0.0.5). v0.0.6 proposes introducing a **Clip** (or Region) as a concept
distinct from `Track` — a source file, a project start time, a source
offset, and a duration — so that "the track" and "what audio is placed on
it, and where" can evolve independently (ADR-009, Proposed).

The current proposal (ADR-010, Proposed) intentionally scopes v0.0.6 to at
most one playable Clip per Track, explicitly excluding clip dragging,
trimming, splitting, crossfades, snapping, and any multi-clip arrangement
behavior — those remain later milestones per `CLAUDE.md`.

No implementation approach (where the `Clip` type lives, how
`AudioEngine`/`TrackPlayer` reason about a clip's project-time placement,
how project duration and EOF logic generalize beyond "track duration = file
duration") has been decided. See
[docs/research/audio-dsp.md](research/audio-dsp.md) for the open questions
feeding that design work, and [docs/DECISIONS.md](DECISIONS.md) for
ADR-009/ADR-010.
