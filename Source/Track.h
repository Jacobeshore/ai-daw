#pragma once

#include <juce_core/juce_core.h>

// Plain data model for a single musical track. Holds identity and mix state
// only — it does not play audio, render UI, or own any audio engine object.
// MainComponent reads/writes this alongside coordinating AudioEngine and
// WaveformDisplay.
class Track
{
public:
    Track();

    juce::Uuid getId() const;

    juce::String getName() const;
    void setName (const juce::String& newName);

    juce::File getSourceFile() const;
    void setSourceFile (const juce::File& file);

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
    juce::File sourceFile;

    float volume { 1.0f };   // unity
    float pan    { 0.0f };   // center

    bool muted  { false };
    bool soloed { false };
};
