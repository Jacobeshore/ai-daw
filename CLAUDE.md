# AI DAW — Claude Code Instructions

## Project

This is a private AI-native Digital Audio Workstation project.

The long-term goal is to create a DAW where musicians can express musical intent in natural language and an AI producer can manipulate the underlying DAW controls.

The AI should eventually be able to control things such as:
- tracks
- volume
- pan
- EQ
- compression
- reverb
- MIDI
- sound design
- arrangement

However, we are intentionally building the traditional audio foundation first.

## Development Stack

- macOS
- C++
- JUCE
- CMake
- Ninja
- VS Code
- Git
- Claude Code
- Python/ML will be introduced later, not yet

JUCE is located at: `external/JUCE`

## Build

Configure:
```bash
CXXFLAGS="-I/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk/usr/include/c++/v1" cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
```

Build:
```bash
CXXFLAGS="-I/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk/usr/include/c++/v1" cmake --build build --parallel
```

Run:
```bash
open "build/AiDaw_artefacts/Debug/AI DAW.app"
```

The `CXXFLAGS` prefix is required on this machine due to a macOS 16 / Command Line Tools issue where the C++ standard library headers are in the SDK but not in the compiler's default search path.

## Development Philosophy

This project MUST be developed incrementally.

- Do not implement features from future milestones unless explicitly requested.
- Do not create speculative abstractions for features that do not exist yet.
- Prefer simple, readable architecture over premature generalization.
- Audio engine logic should remain separate from UI logic.
- Do not silently introduce new libraries, frameworks, dependencies, or architectural layers.
- Do not introduce Python, AI APIs, networking, databases, cloud services, or authentication until explicitly requested.
- Preserve working behavior from previous milestones.

For significant architectural changes:
1. Inspect the current implementation.
2. Explain the proposed change.
3. Make the smallest reasonable change.
4. Build the project.
5. Fix compilation errors.
6. Report what changed.

## Git

- Working milestones should be committed before beginning the next milestone.
- Do not automatically commit or tag changes unless explicitly asked.
- Never rewrite Git history or perform destructive Git operations without explicit permission.

## Project Documentation

Permanent development rules live in this file. Evolving project knowledge —
current state, architecture, decisions, and planning, which change as the
project progresses — lives in `docs/` instead. Before making
recommendations on substantial tasks, consult:

- `docs/STATUS.md` — current branch, milestone, phase, and next action
- `docs/ARCHITECTURE.md` — current implemented architecture, plus a
  clearly labeled Proposed/Under Design section for work not yet built
- `docs/DECISIONS.md` — architecture decision log (Accepted vs. Proposed)
- `docs/ROADMAP.md` — full milestone history and current/future planning
- `docs/WORKFLOW.md` — how work moves from idea to committed code, and the
  roles involved
- `docs/COMMAND_CENTER.md` — operating rules for the "Command Center"
  session that plans, implements, and reviews work here directly (lead
  architect and implementation environment in one session)

`docs/` reflects the project as it evolves and should be kept in sync with
reality; this file's rules above do not change as often and should not be
rewritten to match a docs/ change or an implementation mistake — surface
conflicts between this file and `docs/` instead of silently resolving them.

## Completed Milestones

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

## Next Milestone

### v0.0.6 — Clip / Region Model

Goal:
Separate the concept of a Track from the audio placed on that Track.

Introduce a minimal Clip/Region data model so audio can eventually have:
- a source file
- a project start time
- a source offset
- a duration

Do not design the implementation yet.

Do NOT implement yet:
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
