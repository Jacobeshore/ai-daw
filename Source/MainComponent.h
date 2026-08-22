#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "AudioEngine.h"
#include "WaveformDisplay.h"
#include "Track.h"
#include "TrackComponent.h"

class MainComponent : public juce::AudioAppComponent,
                      private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;

    // juce::AudioSource
    void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;

    // juce::Component
    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    // Groups a Track's model together with its owned UI views so that model
    // and UI can never fall out of index-alignment with each other. Not a
    // Project model — MainComponent still directly owns and iterates a flat
    // collection of these.
    struct TrackRow
    {
        Track track;
        std::unique_ptr<TrackComponent>  trackComponent;
        std::unique_ptr<WaveformDisplay> waveformDisplay;
    };

    void timerCallback() override;
    void addTrack();
    void wireTrackRowCallbacks (TrackRow& row, const juce::Uuid& trackId);
    void recomputeAllTrackGains();
    void refreshAllWaveformProjectDurations();
    void updateTransportButtons();
    TrackRow* findRowById (const juce::Uuid& id);

    AudioEngine engine;

    // Owns heap-allocated TrackRow objects individually; adding a row never
    // relocates existing ones, so a TrackRow* obtained once stays valid.
    juce::OwnedArray<TrackRow> tracks;

    juce::TextButton addTrackButton { "Add Track" };
    juce::TextButton playButton     { "Play" };
    juce::TextButton stopButton     { "Stop" };

    std::unique_ptr<juce::FileChooser> fileChooser;

    juce::Label positionLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
