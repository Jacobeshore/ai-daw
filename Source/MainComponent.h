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
    void timerCallback() override;
    void loadAudio();
    void updateInfoLabels();
    void updateEngineGain();
    void syncTrackComponentFromTrack();

    AudioEngine engine;
    Track track;

    juce::TextButton loadButton  { "Load Audio" };
    juce::TextButton playButton  { "Play" };
    juce::TextButton stopButton  { "Stop" };

    std::unique_ptr<juce::FileChooser> fileChooser;

    TrackComponent trackComponent;
    WaveformDisplay waveformDisplay;
    juce::Label positionLabel;

    juce::Label filenameLabel;
    juce::Label durationLabel;
    juce::Label sampleRateLabel;
    juce::Label channelsLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
