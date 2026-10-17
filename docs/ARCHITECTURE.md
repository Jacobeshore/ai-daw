# Architecture

This document describes the architecture **as implemented through v0.0.6 —
Clip / Region Model** (implemented and manually tested; see
[docs/STATUS.md](STATUS.md) for exact commit/tag status). For anything not
yet built, see [Proposed / Under Design](#proposed--under-design) at the
end of this file.

## Component overview

```
MainComponent (JUCE AudioAppComponent, message thread)
 │
 ├─ owns: AudioEngine engine
 │
 ├─ owns: juce::OwnedArray<TrackRow> tracks
 │         (TrackRow is a private struct nested in MainComponent)
 │         each TrackRow owns:
 │           ├─ Track               track            (pure data model + optional Clip)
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
When a file is loaded, `MainComponent` constructs a `Clip` spanning the
whole file at project start 0 and stores it on the `Track` (ADR-009) — there
is no UI yet for placing a clip anywhere else.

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
 │         — each constructed with a read-only pointer to projectPositionSamples (ADR-014)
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
 │         (wraps an AudioSubsectionReader over [sourceOffset, sourceOffset+duration) — ADR-012)
 ├─ owns: juce::AudioTransportSource transportSource
 │         (per-track gain lives here; transport start/stop lives here)
 └─ holds: the clip's project-time window (clipStartSampleProject/clipEndSampleProject,
           cached from Clip's projectStartSeconds/durationSeconds — ADR-013, ADR-014)
```

`TrackPlayer` is the playback of one `Track`'s single `Clip` (ADR-014): a
bounded region of a source file, played through a transport, placed at a
project-time start, exposed as an `AudioSource` the mixer can pull from.
Through v0.0.5 it knew nothing beyond "play this whole file"; as of v0.0.6
it additionally holds the clip's project-time window and renders only the
portion of each output block that overlaps it — see
[Clip and project-time placement](#clip-and-project-time-placement) below.
It still contains no mixing, panning, or effects logic — gain only.
`AudioEngine` remains the only thing that knows about the *set* of tracks
and the *shared* timeline.

`Track` is a pure data model (id, name, volume, pan, mute, solo, plus an
optional `Clip` as of v0.0.6) with no audio or UI code in it at all — see
ADR-001. It no longer holds a source file directly; that moved onto `Clip`
(ADR-009).

`Clip` (new in v0.0.6, `Source/Clip.h`) is a plain pure-data struct: `id`,
`sourceFile`, `projectStartSeconds`, `sourceOffsetSeconds`,
`durationSeconds`, plus a `projectEndSeconds()` convenience method. No
playback objects, no DSP, no UI. `Track` holds at most one, as
`std::optional<Clip>` (ADR-011) — never a list — because v0.0.6's engine
only correctly supports one clip per track.

`TimelineMapping` (header-only, stateless) provides the one conversion every
`WaveformDisplay` row uses identically: project-timeline seconds ↔
horizontal pixel position, so a given x-coordinate means the same project
time in every row regardless of that row's own audio duration. Unchanged by
v0.0.6.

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
- `projectDurationSamples` — recomputed as
  `max(clip.projectStartSeconds + clip.durationSeconds)` across all loaded
  tracks (generalized in v0.0.6 from the v0.0.5 `max(file duration)` —
  ADR-009), on every `loadTrack` and in `prepareToPlay`.
- `projectPlaying` — set on `play()`/`stop()`; cleared by the audio callback
  itself when position reaches duration.

All three are stored as sample counts (not seconds) specifically so the
audio callback can update them with plain atomic integer operations — see
[Real-time audio thread vs. message thread](#real-time-audio-thread-vs-message-thread).
As of v0.0.6, each `TrackPlayer` also reads `projectPositionSamples`
directly (relaxed, read-only) to know the current block's project-start
sample — see below.

On seek (`setProjectPosition`), every `TrackPlayer` is repositioned, and —
if the project is currently playing — every `TrackPlayer` is re-issued
`play()` (a no-op if already playing). This is what makes a track that
previously auto-stopped at its own EOF audible again after seeking
backward past that point.

## Clip and project-time placement

`AudioTransportSource` has no notion of the project timeline (ADR-002), so
`TrackPlayer` computes a clip's placement itself (ADR-014), not in a
separate layer. Given global project time `P` and a clip with project
start `S`, source offset `O`, and duration `D`:

```
P <  S        →  silence
S <= P < S+D  →  source time = O + (P - S)
P >= S+D      →  silence
```

`TrackPlayer::getNextAudioBlock` implements this as a per-block sample
overlap (ADR-013): it clears the destination buffer, computes
`overlapStart = max(blockStart, clipStartSampleProject)` and
`overlapEnd = min(blockEnd, clipEndSampleProject)` against
`projectPositionSamples`, and — only if `overlapEnd > overlapStart` —
pulls exactly that sub-range from `transportSource` into the existing
buffer via a stack-allocated `AudioSourceChannelInfo` (no temporary
buffer). If there's no overlap, `transportSource` is not pulled at all, so
its internal position stays frozen until the playhead reaches the clip's
start. No allocation, file I/O, `start()`/`stop()`, UI mutation, or
`ChangeBroadcaster` call happens anywhere in this path (ADR-006, ADR-013).

The bounded-source read itself uses `AudioSubsectionReader` (ADR-012):

```
AudioFormatReader → AudioSubsectionReader → AudioFormatReaderSource → AudioTransportSource
```

`TrackPlayer::loadFile` builds this chain from the clip's
`sourceOffsetSeconds`/`durationSeconds` (converted to source-file samples
via the file's native sample rate) instead of reading the whole file
directly. For v0.0.6, every clip is constructed by `MainComponent` at
offset 0 spanning the whole file, so this chain is a transparent
pass-through and playback is unchanged from v0.0.5 — confirmed by manual
testing. `WaveformDisplay` still draws `[0, D]` against the shared project
duration; drawing a clip's actual placement (`[S, S+D]`) has no UI yet and
remains future work (see below).

`setPosition(double projectSeconds)` maps project time to clip-local
transport time: `transportSource.setPosition(jlimit(0.0, clipDurationSeconds,
projectSeconds - clipStartSeconds))`. `AudioEngine` keeps calling it with
raw project seconds and stays unaware of clip offsets.

## Real-time audio thread vs. message thread

```
                 ┌────────────────────────────────────────────┐
   AUDIO THREAD  │  device callback                            │
   (real-time)   │   → MainComponent::getNextAudioBlock         │
                 │      → AudioEngine::getNextAudioBlock         │
                 │         → MixerAudioSource::getNextAudioBlock  │
                 │            → TrackPlayer::getNextAudioBlock[i]  │
                 │               → reads projectPositionSamples      │
                 │                 (relaxed) to find block/clip overlap
                 │               → AudioTransportSource::getNextAudioBlock
                 │                 (only for the overlapping sub-range)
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
setGain`, which JUCE documents as safe to call from another thread). As of
v0.0.6, `projectPositionSamples` has a second class of reader — every
`TrackPlayer`, on the audio thread, alongside `AudioEngine`'s own
`fetch_add` — still a single relaxed atomic with no new synchronization
primitive (ADR-014). No file I/O, allocation, locking, or UI mutation
happens inside `getNextAudioBlock` at any level of this call stack
(ADR-006). Track loading (`AudioEngine::loadTrack`) is only permitted while
the project transport is stopped, and is rejected outright — not queued —
while playing, precisely because it allocates and touches non-real-time-safe
JUCE objects (`AudioFormatReaderSource`, `AudioTransportSource::setSource`).

## Ownership summary

- `MainComponent` owns `AudioEngine` and every `TrackRow` (and therefore
  every `Track`, `TrackComponent`, `WaveformDisplay`).
- `AudioEngine` owns `MixerAudioSource` and every `TrackPlayer` (via
  `trackPlayers`); it hands the mixer a raw, non-owning pointer to each
  (`deleteWhenRemoved = false`) and must call `mixer.removeAllInputs()`
  before its own `trackPlayers` vector is destroyed, so the mixer never
  holds a dangling pointer during teardown.
- `TrackPlayer` owns its `AudioFormatReaderSource` (which in turn owns the
  `AudioSubsectionReader`, which owns the base `AudioFormatReader` — all via
  the existing delete-flag chain, extended one link) and
  `AudioTransportSource`. It holds a non-owning pointer to `AudioEngine`'s
  `projectPositionSamples`.
- `Track` owns at most one `Clip` (`std::optional<Clip>`) — pure data, no
  playback object of its own; the actual playback state lives in the
  corresponding `TrackPlayer`, kept in sync by `MainComponent`.
- Nothing outside `AudioEngine` holds a `TrackPlayer*`; everything outside
  addresses tracks by their stable `juce::Uuid`.

## Proposed / Under Design

Nothing is currently proposed beyond what's implemented above. v0.0.6 shipped
exactly its scoped goal (Clip distinct from Track, one clip per track,
project-time placement, real-time-safe boundary rendering) with no UI for
placing, moving, or trimming a clip anywhere other than "the whole file, at
project start 0."

Explicitly **not** designed or scheduled yet (per `CLAUDE.md` and
[docs/ROADMAP.md](ROADMAP.md)): multiple clips per track, clip dragging,
trimming, splitting, crossfades, snapping, automation, effects, MIDI, AI,
recording, project save/load, VST hosting. When multiple clips per track is
taken up, expect the representation change ADR-011 already flags
(`std::optional<Clip>` → some multi-clip container) and likely a dedicated
per-track playback layer that ADR-014 deliberately avoided introducing
early — see ADR-014's consequences.

See [docs/research/daw-architecture.md](research/daw-architecture.md) and
[docs/research/audio-dsp.md](research/audio-dsp.md) for the research behind
the v0.0.6 design, and [docs/DECISIONS.md](DECISIONS.md) (ADR-009 through
ADR-014) for the individual decisions.
