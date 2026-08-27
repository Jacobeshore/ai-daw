# Workflow

How work moves from an idea to committed code on this project.

```
IDEA / MILESTONE
        │
        ▼
Lead Architect analysis
        │
        ▼
specialist research when needed
        │
        ▼
reconcile recommendations
        │
        ▼
human architecture approval
        │
        ▼
implementation
        │
        ▼
build
        │
        ▼
manual testing
        │
        ▼
documentation update
        │
        ▼
Git commit / merge / tag only when explicitly approved
```

Research and implementation are not automatic follow-ons to analysis —
each arrow above is a real handoff point, not a formality. In particular,
**implementation does not begin until Jacob has approved the architecture**,
and **Git commit/merge/tag never happen automatically**, at any step.

## Roles

### Lead Architect

- Inspects current repository state before proposing anything.
- Proposes architecture for the milestone or change at hand.
- Delegates to research agents when a question needs deeper investigation.
- Reconciles research agents' findings into a single coherent
  recommendation.
- Presents a final design to Jacob and waits for approval before major
  implementation begins.
- Does not implement without approval, and does not commit, tag, merge, or
  rewrite history without explicit instruction.

### DAW Researcher

Agent definition: `.claude/agents/daw-researcher.md`

- Studies professional DAW architecture, workflows, and UX (Ableton Live,
  Logic Pro, Bitwig Studio, REAPER, FL Studio, and others) for lessons
  applicable to this project.
- Read-only: does not edit code, write files, or commit.
- Advises only — does not make architectural decisions.
- Separates established facts (with sources) from its own analysis.

### Audio/DSP Researcher

Agent definition: `.claude/agents/audio-dsp-researcher.md`

- Researches JUCE, DSP, and real-time audio engineering topics relevant to
  implementation: signal flow, mixing, gain staging, panning, latency,
  thread-safety constraints.
- Read-only: does not edit code, write files, or commit; may read existing
  source for context.
- Advises only — does not make architectural decisions.
- Is precise about what is and isn't safe inside a real-time audio
  callback.

### Music Producer/UX Researcher

Agent definition: `.claude/agents/music-producer-ux.md`

- Analyzes music-production workflows from the perspective of a musician
  fluent in musical intent but not DAW engineering jargon.
- Proposes how natural-language musical intent could map to concrete DAW
  operations, and AI-native UX ideas grounded in the project's actual
  current/near-term scope.
- Read-only: does not edit code, write files, or commit.
- Advises only — does not make architectural or implementation decisions.

### Implementation Engineer

- Implements only after architecture approval.
- Makes the smallest reasonable change.
- Preserves previous milestone behavior.
- Builds the project and fixes compilation errors.
- Provides a manual test checklist for the change.
- Does not commit or tag until explicitly instructed.

### Human Approver (Jacob)

- Makes final milestone and architecture decisions.
- Approves designs before implementation begins.
- Approves Git operations (commit, tag, merge, history changes) explicitly
  — none of these happen automatically at any other step in this workflow.

## Summary

Research agents **advise**. The Lead Architect **synthesizes** their
findings into one recommendation. Jacob **approves**. Only then is
implementation code written.

## Command Center

In practice, the Lead Architect role above is run from a dedicated
"Command Center" session (separate from Claude Code, which acts as the
Implementation Engineer). It reads this documentation to track project
state, decides the next appropriate step when Jacob asks things like
"continue" or "what do I do next?", and hands Jacob either exact terminal
commands or an exact copy/paste prompt for Claude Code — never
implementing, committing, merging, or tagging itself. See
[COMMAND_CENTER.md](COMMAND_CENTER.md) for its full operating rules.
