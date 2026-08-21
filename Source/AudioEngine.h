#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

class AudioEngine : public juce::AudioSource
{
public:
    AudioEngine();
    ~AudioEngine() override;

    // Returns true on success. On failure, errorMessage is populated.
    bool loadFile (const juce::File& file, juce::String& errorMessage);

    void play();
    void stop();

    bool isPlaying() const;
    bool isFileLoaded() const;

    juce::String getFilename()    const;
    double        getDuration()   const;   // seconds
    double        getSampleRate() const;
    int           getNumChannels() const;

    // Transport position, in seconds.
    double getCurrentPosition() const;
    void   setPosition (double seconds);   // clamped to [0, duration]

    // Linear output gain. Encapsulates AudioTransportSource::setGain/getGain.
    void  setGain (float gain);
    float getGain() const;

    // juce::AudioSource interface — called by the device on the audio thread
    void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;

private:
    juce::AudioFormatManager                        formatManager;
    std::unique_ptr<juce::AudioFormatReaderSource>  readerSource;
    juce::AudioTransportSource                      transportSource;

    juce::String filename;
    double       fileSampleRate { 0.0 };
    int          fileNumChannels { 0 };
    double       fileDuration { 0.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioEngine)
};
