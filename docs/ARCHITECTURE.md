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

**Nothing below this line is implemented.** It describes the reconciled
design direction for v0.0.6 — an initial Claude Code architecture analysis
plus two specialist research passes (`daw-researcher`,
`audio-dsp-researcher`), reconciled into one recommendation — and must not
be read as current behavior. It is still **Proposed**: a concrete
implementation design and Jacob's approval are still pending before any of
this is built (see [docs/STATUS.md](STATUS.md) for current phase).

### The reconciled model

```
Track                         Clip (0 or 1 per Track, v0.0.6)
 - id                          - id
 - name                        - sourceFile
 - volume                      - projectStartSeconds
 - pan                         - sourceOffsetSeconds
 - muted                       - durationSeconds
 - soloed
 (no sourceFile — moves        (pure data: no playback objects,
  onto Clip)                    no DSP, no UI)
```

Today, `Track` conflates "the mixer channel" (name, volume, pan, mute,
solo — ADR-001) with "the one audio file placed on it," and every loaded
file begins playback at project time 0 (an explicit, named limitation of
v0.0.5). The reconciled direction (ADR-009) separates these: `Track` keeps
only channel/mixer identity; `sourceFile` moves onto a new `Clip` type
together with its placement in project time. `Track` holds at most one
`Clip` for v0.0.6, represented as `std::optional<Clip>` rather than a list,
so the one-clip constraint is visible in the type itself (ADR-010,
ADR-011) — multiple clips per track, dragging, trimming, splitting,
crossfades, snapping, and any other multi-clip arrangement behavior remain
later milestones per `CLAUDE.md`.

### Project-time placement

Given global project time `P` and a clip with project start `S`, source
offset `O`, and duration `D`:

```
P <  S        →  silence
S <= P < S+D  →  source time = O + (P - S)
P >= S+D      →  silence
```

Project duration generalizes from `max(track file duration)` to
`max(clip.projectStartSeconds + clip.durationSeconds)` across all tracks.
`TimelineMapping` needs no change — it already maps arbitrary project
seconds to pixels and back, regardless of what determines project duration.
`WaveformDisplay` will eventually draw a clip over `[S, S+D]` in project
time while rendering the underlying audio range `[O, O+D]`; click-to-seek
stays global-project-time seeking, unchanged.

### Bounded source playback (proposed)

`AudioSubsectionReader` is the identified JUCE primitive for representing
`[O, O+D)` of a source file without hand-rolled trimming:

```
AudioFormatReader → AudioSubsectionReader → AudioFormatReaderSource → AudioTransportSource
```

This extends, rather than replaces, `TrackPlayer`'s existing chain
(ADR-012). One `TrackPlayer` per `Track` remains the preferred architecture
while v0.0.6 supports at most one Clip per track.

### Real-time boundary rendering (proposed)

`AudioTransportSource` has no notion of the project timeline, so the
silence-before/after-clip logic above must be applied every audio callback,
without violating the existing real-time-safety rule (ADR-006):
`AudioTransportSource::start()`/`stop()`, file I/O, allocation, UI
mutation, `ChangeBroadcaster`/control-thread cleanup, and playback-object
creation/destruction all stay off the audio thread, exactly as today.

The proposed approach (ADR-013) computes, per output block, the sample
overlap between the block's project-sample range and the clip's
project-sample range (`overlapStart = max(blockStart, clipStart)`,
`overlapEnd = min(blockEnd, clipEnd)`), rendering only that overlapping
portion of the destination buffer via `AudioSourceChannelInfo`'s
`startSample`/`numSamples` — no temporary buffer allocation — and clearing
the rest. Clip boundaries are sample-accurate, not quantized to whole
buffers.

**Not yet decided:** which layer owns this overlap computation —
`TrackPlayer` itself, or a new layer between `AudioEngine` and
`TrackPlayer`. This is the specific question the next (final)
implementation-design pass needs to resolve before any code is written.

See [docs/research/daw-architecture.md](research/daw-architecture.md) and
[docs/research/audio-dsp.md](research/audio-dsp.md) for the full research
behind this direction, and [docs/DECISIONS.md](DECISIONS.md) (ADR-009
through ADR-013) for the individual decisions and their status.
