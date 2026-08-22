#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

// One track's playback chain: a single audio file read through a transport.
// Registered directly with AudioEngine's MixerAudioSource (deleteWhenRemoved
// = false — AudioEngine owns the lifetime). Holds no mixing, pan, or effects
// logic — gain only. Does not know about the shared project timeline; that
// is coordinated externally by AudioEngine.
class TrackPlayer : public juce::AudioSource
{
public:
    explicit TrackPlayer (const juce::Uuid& trackId);
    ~TrackPlayer() override;

    juce::Uuid getTrackId() const;

    // Returns true on success. On failure, errorMessage is populated.
    bool loadFile (const juce::File& file, juce::AudioFormatManager& formatManager,
                   juce::String& errorMessage);

    // Starts/resumes playback. Safe to call even if already playing (no-op),
    // and is how a track that auto-stopped at its own EOF is made audible
    // again after a backward seek.
    void play();
    void stop();

    bool isFileLoaded() const;
    double getDuration() const;   // seconds

    // Transport position, in seconds. Does not itself resume playback.
    void setPosition (double seconds);

    void  setGain (float gain);
    float getGain() const;

    // juce::AudioSource — called by MixerAudioSource
    void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;

private:
    juce::Uuid id;

    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    juce::AudioTransportSource                      transportSource;

    double fileDuration { 0.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TrackPlayer)
};
