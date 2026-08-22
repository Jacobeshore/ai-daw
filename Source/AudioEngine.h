#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <atomic>
#include <memory>
#include <vector>
#include "TrackPlayer.h"

// Coordinates multiple TrackPlayers on one shared project timeline. Owns the
// MixerAudioSource that sums their output and the minimal global transport
// state (playing/position/duration) that no individual TrackPlayer's own
// AudioTransportSource is allowed to be the source of truth for, since a
// shorter track's transport auto-stops at its own EOF while the project
// should keep going.
class AudioEngine : public juce::AudioSource
{
public:
    AudioEngine();
    ~AudioEngine() override;

    // Track lifecycle. Only valid while the project transport is stopped —
    // returns false (with errorMessage set) otherwise.
    bool loadTrack (const juce::Uuid& trackId, const juce::File& file, juce::String& errorMessage);

    // Shared project transport.
    void play();
    void stop();
    bool isProjectPlaying() const;

    double getProjectPosition() const;              // seconds
    void   setProjectPosition (double seconds);      // clamped; fans out to all tracks
    double getProjectDuration() const;               // seconds; max of loaded track durations

    // Per-track control, addressed by the track's stable id.
    void   setTrackGain (const juce::Uuid& trackId, float gain);
    double getTrackDuration (const juce::Uuid& trackId) const;

    // juce::AudioSource — called by the device on the audio thread
    void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;

private:
    TrackPlayer*       findTrackPlayer (const juce::Uuid& trackId);
    const TrackPlayer* findTrackPlayer (const juce::Uuid& trackId) const;
    void recomputeProjectDuration();

    juce::AudioFormatManager formatManager;
    juce::MixerAudioSource   mixer;

    std::vector<std::unique_ptr<TrackPlayer>> trackPlayers;

    // Global project clock. Written from the audio callback (position,
    // playing-at-end) and from the message thread (playing on Play/Stop,
    // position on seek, duration on load); read from both. Never derived
    // from any individual TrackPlayer's own transport position.
    std::atomic<int64_t> projectPositionSamples { 0 };
    std::atomic<int64_t> projectDurationSamples { 0 };
    std::atomic<bool>    projectPlaying { false };

    double deviceSampleRate { 0.0 };   // set in prepareToPlay; audio-thread sequence only

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioEngine)
};
