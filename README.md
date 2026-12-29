# AI DAW

A macOS app for playing and mixing several audio tracks in sync, written in C++ with JUCE. It's the foundation for a music studio you could control by describing what you want to hear.

**The AI part isn't built yet.** I'm building the audio engine first, because an assistant is only useful if the controls underneath it work.

<!-- DEMO: record 60 to 90 seconds, then drag the video in right here using GitHub's editor. -->

## What it does

- Loads WAV and AIFF files, one per track
- Plays every track in sync with one Play and Stop
- Shows a waveform and moving playhead for each track, on a shared time scale
- Jumps to any point when you click a waveform, even while playing
- Volume, mute and solo for each track

## How it works

```
 MainComponent        the window: buttons, track rows, waveforms
      │
 AudioEngine          one project clock shared by every track
      │
 MixerAudioSource     adds the tracks together
      │
 TrackPlayer × N      plays one clip, only while the clock is inside it
```

- **`Track`** stores settings such as name, volume and mute. **`Clip`** stores which audio plays and when. Neither one knows about the screen or the speakers.
- **`AudioEngine`** keeps the project's position as a count of audio samples, so it doesn't drift the way repeated decimal math can.

## What was hard

**Tracks of different lengths.** JUCE's player stops when its own file ends. With a 20 second track and a 60 second one, no single track can be trusted to say when the song is over. The fix was one project clock that belongs to the engine. Short tracks go silent at their end, and come back if you jump to an earlier point.

**Never keeping the speakers waiting.** The audio callback has to finish on time, every time, or you hear a click. This project's callback code doesn't allocate memory, open files, take locks or touch the screen. The window and the audio thread share position and play state through atomic values.

**Placing audio on a timeline.** For each small block of sound, `TrackPlayer` works out which samples overlap its clip and plays only those:

```
start = max(block start, clip start)
end   = min(block end,   clip end)
play only if end > start
```

The reasons behind each choice, including the ones that were turned down, are in the [decision log](docs/DECISIONS.md).

## Run it

You need a Mac with Apple's Command Line Tools, CMake 3.22 or newer, and Ninja.

```bash
git clone --recurse-submodules https://github.com/Jacobeshore/ai-daw.git
cd ai-daw
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
open "build/AiDaw_artefacts/Debug/AI DAW.app"
```

If the build can't find the C++ standard library headers, put this in front of both `cmake` commands:

```bash
CXXFLAGS="-I/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk/usr/include/c++/v1"
```

## Status

The latest version is **v0.0.6**. Each version has a Git tag and is tested by hand with a checklist. There are no automated tests yet.

**Known gaps**
- The pan slider moves but doesn't change the sound yet
- Every clip starts at the beginning, because there's no way to drag or trim clips yet
- You can't add a track while audio is playing
- Projects can't be saved

**Ideas for later**
- Dragging and trimming clips
- Effects such as EQ, compression and reverb
- A set of commands an AI assistant could use, with every change visible and undoable

More detail: [architecture](docs/ARCHITECTURE.md) and [version history](docs/ROADMAP.md).

## How I built this

I'm a math and computer science student at UC San Diego, and a saxophone player. I build this with Claude Code: I set the goals, approve each design before any code is written, and test every version by listening. Claude does much of the design work and writes much of the code. The [workflow notes](docs/WORKFLOW.md) show how that works.

[JUCE](https://github.com/juce-framework/JUCE) is included as a submodule and has its own license.
