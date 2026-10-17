#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <atomic>

// One track's playback chain: a bounded region of one audio file, read
// through a transport, placed on the shared project timeline. Registered
// directly with AudioEngine's MixerAudioSource (deleteWhenRemoved = false —
// AudioEngine owns the lifetime). Holds no mixing, pan, or effects logic —
// gain only.
//
// It is given a read-only pointer to AudioEngine's project sample clock so
// that, each audio block, it can render only the portion of the block that
// overlaps its clip's project-time window and leave the rest silent —
// without touching the transport's play/stop state. The clip's source
// offset/duration are represented by an AudioSubsectionReader in the chain.
class TrackPlayer : public juce::AudioSource
{
public:
    TrackPlayer (const juce::Uuid& trackId, const std::atomic<int64_t>* projectClockSamples);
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
    double getDuration() const;            // the clip's own duration, seconds
    double getProjectEndSeconds() const;   // clip start + clip duration, seconds

    // Seek target in project-timeline seconds. Mapped internally to a
    // clip-local transport position. Does not itself resume playback.
    void setPosition (double projectSeconds);

    void  setGain (float gain);
    float getGain() const;

    // juce::AudioSource — called by MixerAudioSource
    void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;

private:
    // Recomputes clipStartSampleProject / clipEndSampleProject from the clip
    // seconds and deviceSampleRate. Safe to call before the device rate is
    // known (leaves the window empty until prepareToPlay runs).
    void recomputeClipSampleWindow();

    juce::Uuid id;

    // Non-owning; points at AudioEngine::projectPositionSamples. Read once at
    // the top of every getNextAudioBlock to know this block's project start.
    const std::atomic<int64_t>* projectClockSamples { nullptr };

    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    juce::AudioTransportSource                      transportSource;

    double clipStartSeconds    { 0.0 };
    double clipDurationSeconds { 0.0 };
    double deviceSampleRate    { 0.0 };

    int64_t clipStartSampleProject { 0 };
    int64_t clipEndSampleProject   { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TrackPlayer)
};
