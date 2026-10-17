# Research: Producer / UX Philosophy

Concise, persistent statement of the project's long-term UX philosophy —
not a chat log. Owner: `music-producer-ux` agent
(`.claude/agents/music-producer-ux.md`). Read-only research; does not
itself decide this project's architecture. Source: `CLAUDE.md`'s project
description.

## Musician expresses intent

The long-term goal is a DAW where a musician expresses **musical intent in
natural language** — not DAW engineering jargon — and the system figures
out what that means in terms of concrete controls (tracks, volume, pan,
EQ, compression, reverb, MIDI, sound design, arrangement, per `CLAUDE.md`).
The musician should not need to know the engineering vocabulary for what
they want to happen.

## AI eventually translates intent into structured DAW actions

The AI producer's job, when it exists, is to translate that natural-language
intent into a **structured set of DAW actions** — not to freeform-generate
audio or bypass the DAW's own control surface. This implies (not yet
built, not yet designed) a structured command/action API sitting between
"what the AI decided" and "what actually changes in the project" — noted
directionally in [ROADMAP.md](../ROADMAP.md)'s Later section, with no
committed milestone number yet.

## Operations must remain visible, editable, and undoable

Whatever the AI producer eventually does, it must show up as visible,
editable, undoable operations within the DAW — not as an opaque black-box
transformation. A musician should be able to see what changed, adjust it
by hand, or undo it, the same as any manual edit. This is a standing
constraint on any future AI-producer design, not yet implemented or
formally specified.

## Traditional DAW foundation comes first

The project is intentionally building the traditional audio foundation
first (`CLAUDE.md`: "we are intentionally building the traditional audio
foundation first"). Completed milestones through v0.0.5, and the planned
v0.0.6 Clip model, are all traditional-DAW groundwork — no AI, natural
language, or intent-translation work has started, and none is in scope
until that foundation is further along.

## AI should not directly own the real-time audio callback

Whatever form the AI producer takes, it operates at the level of DAW
actions/commands — it does not itself run inside, or take ownership of,
the real-time audio callback. The real-time audio path
(`AudioEngine`/`TrackPlayer`/the audio thread boundary documented in
[ARCHITECTURE.md](../ARCHITECTURE.md)) remains deterministic, allocation-free
control-thread-triggered code, regardless of what eventually decides to
call `play()`, `setTrackGain()`, or a future structured action.

## Open / not yet researched

- No specific natural-language-intent → DAW-operation mappings have been
  proposed yet for this project (e.g. "make the chorus feel bigger" → some
  concrete operation) — that work has not been requested and nothing here
  should be read as an established mapping.
- No UX design for how AI-proposed changes would be surfaced/confirmed to
  the musician exists yet.
