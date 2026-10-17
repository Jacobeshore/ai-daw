#pragma once

#include <juce_core/juce_core.h>

// Plain data describing one region of audio placed on a track: which file it
// comes from, where it starts on the shared project timeline, where playback
// begins inside the source file, and how long it lasts. Pure data, like
// Track — no JUCE components, no audio objects, no DSP.
//
// v0.0.6 wires at most one Clip per Track, always spanning the whole file
// from project time 0 (projectStartSeconds == 0, sourceOffsetSeconds == 0).
// The richer fields exist so later milestones can place/trim clips without a
// data-model rework.
struct Clip
{
    juce::Uuid id;
    juce::File sourceFile;
    double projectStartSeconds { 0.0 };
    double sourceOffsetSeconds { 0.0 };
    double durationSeconds     { 0.0 };

    double projectEndSeconds() const { return projectStartSeconds + durationSeconds; }
};
