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

## Next Milestone

### v0.0.2 — Waveform and Transport Visualization

Planned features:
- Visualize loaded audio waveform
- Display moving playhead during playback
- Display current playback time
- Allow seeking through the waveform
