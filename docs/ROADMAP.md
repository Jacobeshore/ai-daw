# Roadmap

Detailed milestone history, moved here from `CLAUDE.md`. `CLAUDE.md` still
lists these milestones as permanent project record; this file is where
milestone planning is tracked and kept current going forward.

## Completed milestones

### v0.0.1 — Basic Audio Playback

- Standalone JUCE macOS application
- System audio initialization
- WAV/AIFF loading
- Filename, duration, sample rate, and channel count display
- Play and Stop
- Correct end-of-file behavior
- Replay after reaching end
- `AudioEngine` separated from UI

Git tag: `v0.0.1`

### v0.0.2 — Waveform and Transport Visualization

- Waveform visualization using `AudioThumbnail`
- Moving playhead
- Current playback time
- Click-to-seek while stopped or playing
- Preserved v0.0.1 playback behavior

Git tag: `v0.0.2`

### v0.0.3 — Track Data Model

- `Track` data model introduced
- Stable track ID
- Track name
- Source audio file
- Volume state
- Pan state
- Mute state
- Solo state
- `MainComponent` owns and coordinates the `Track`
- No changes to `AudioEngine` or `WaveformDisplay` behavior
- Exactly one active track remains supported

Git tag: `v0.0.3`

### v0.0.4 — Track Controls

- Dedicated `TrackComponent`
- Track name display
- Volume control
- Pan control
- Mute button
- Solo button
- Real playback volume control through `AudioEngine` gain
- Real mute behavior while preserving stored `Track` volume
- Solo stored as state only (not yet wired to playback behavior)
- Pan stored as state only (not yet wired to playback behavior)
- `TrackComponent` remains decoupled from `AudioEngine`
- `MainComponent` remains the coordinator

Git tag: `v0.0.4`

### v0.0.5 — Multitrack Playback Foundation

- Multiple synchronized audio tracks
- `TrackPlayer` as the per-track playback layer
- `MixerAudioSource` for summing tracks
- Global project transport independent of any single track
- Atomic sample-based project position and duration
- Shared Play / Stop / Seek
- Support for tracks with different durations
- Shorter tracks becoming silent at EOF while longer tracks continue
- Seeking backward after EOF restoring shorter-track playback
- Shared project-time waveform scale across every track
- `TimelineMapping` helper
- `TrackRow` grouping for `Track` + `TrackComponent` + `WaveformDisplay`
- Independent per-track volume and mute
- Solo-In-Place behavior
- Add Track restricted while playback is active
- Pan remains state-only
- All audio sources still begin at project time 0

Git tag: `v0.0.5`

## Current planned milestone

### v0.0.6 — Clip / Region Model

**Goal:** Separate the concept of a Track from the audio placed on that
Track.

Introduce a minimal Clip/Region data model so audio can eventually have:
- a source file
- a project start time
- a source offset
- a duration

Architecture analysis and specialist research (`daw-researcher`,
`audio-dsp-researcher`) are complete and reconciled into a recommended
direction, but design is not yet finalized — see [DECISIONS.md](DECISIONS.md)
(ADR-009 through ADR-013, all Proposed) and
[ARCHITECTURE.md](ARCHITECTURE.md#proposed--under-design) for where this
stands, and [STATUS.md](STATUS.md) for current phase. A concrete
implementation design and Jacob's approval are still required before
implementation begins.

**Do NOT implement yet (out of scope for v0.0.6):**
- clip dragging
- trimming
- splitting
- crossfades
- snapping
- automation
- effects
- MIDI
- AI
- recording
- project save/load
- VST hosting

Those belong to later milestones.

## Later

Broad areas of future work, intentionally **not** assigned specific
milestone numbers yet:

- Mixer / effects (EQ, compression, reverb, routing)
- A structured DAW command/action API (the interface an AI producer would
  eventually call)
- AI producer — natural-language musical intent translated into DAW
  operations, with results remaining visible, editable, and undoable (see
  [docs/research/producer-ux.md](research/producer-ux.md))

These are directional, not committed. Do not treat anything in this section
as scheduled or scoped until it is broken out into its own milestone above.
