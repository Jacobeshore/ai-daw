#pragma once

#include <juce_core/juce_core.h>
#include <optional>
#include "Clip.h"

// Plain data model for a single musical track. Holds identity and mix state
// only — it does not play audio, render UI, or own any audio engine object.
// MainComponent reads/writes this alongside coordinating AudioEngine and
// WaveformDisplay.
//
// The audio placed on the track lives in an optional Clip (v0.0.6): a track
// has zero or one clip. The source file moved off Track onto Clip — a track
// is a mixer channel, a clip is content in time.
class Track
{
public:
    Track();

    juce::Uuid getId() const;

    juce::String getName() const;
    void setName (const juce::String& newName);

    bool hasClip() const;
    const std::optional<Clip>& getClip() const;
    void setClip (Clip newClip);
    void clearClip();

    float getVolume() const;
    void setVolume (float newVolume);

    float getPan() const;
    void setPan (float newPan);

    bool isMuted() const;
    void setMuted (bool shouldBeMuted);

    bool isSoloed() const;
    void setSoloed (bool shouldBeSoloed);

private:
    juce::Uuid id;
    juce::String name;
    std::optional<Clip> clip;

    float volume { 1.0f };   // unity
    float pan    { 0.0f };   // center

    bool muted  { false };
    bool soloed { false };
};
