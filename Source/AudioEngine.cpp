#include "AudioEngine.h"

AudioEngine::AudioEngine()
{
    formatManager.registerBasicFormats();
}

AudioEngine::~AudioEngine()
{
    transportSource.setSource (nullptr);
}

bool AudioEngine::loadFile (const juce::File& file, juce::String& errorMessage)
{
    auto* reader = formatManager.createReaderFor (file);
    if (reader == nullptr)
    {
        errorMessage = "Could not read file: unsupported format or corrupt file.";
        return false;
    }

    auto newReaderSource = std::make_unique<juce::AudioFormatReaderSource> (reader, true);

    transportSource.stop();
    transportSource.setSource (nullptr);
    readerSource.reset();

    // Pass the file's native sample rate so AudioTransportSource handles resampling.
    transportSource.setSource (newReaderSource.get(), 0, nullptr, reader->sampleRate);

    filename        = file.getFileName();
    fileSampleRate  = reader->sampleRate;
    fileNumChannels = static_cast<int> (reader->numChannels);
    fileDuration    = static_cast<double> (reader->lengthInSamples) / reader->sampleRate;

    readerSource = std::move (newReaderSource);
    return true;
}

void AudioEngine::play()
{
    if (readerSource != nullptr)
    {
        // Only rewind if the previous playback ran to completion — this
        // preserves "replay after reaching end" while still allowing
        // playback to resume from a seeked position.
        if (transportSource.hasStreamFinished())
            transportSource.setPosition (0.0);

        transportSource.start();
    }
}

void AudioEngine::stop()
{
    transportSource.stop();
}

bool AudioEngine::isPlaying() const   { return transportSource.isPlaying(); }
bool AudioEngine::isFileLoaded() const { return readerSource != nullptr; }

juce::String AudioEngine::getFilename()    const { return filename; }
double       AudioEngine::getDuration()    const { return fileDuration; }
double       AudioEngine::getSampleRate()  const { return fileSampleRate; }
int          AudioEngine::getNumChannels() const { return fileNumChannels; }

double AudioEngine::getCurrentPosition() const
{
    return transportSource.getCurrentPosition();
}

void AudioEngine::setPosition (double seconds)
{
    if (readerSource == nullptr)
        return;

    transportSource.setPosition (juce::jlimit (0.0, fileDuration, seconds));
}

void  AudioEngine::setGain (float gain) { transportSource.setGain (gain); }
float AudioEngine::getGain() const      { return transportSource.getGain(); }

void AudioEngine::prepareToPlay (int samplesPerBlockExpected, double sampleRate)
{
    transportSource.prepareToPlay (samplesPerBlockExpected, sampleRate);
}

void AudioEngine::getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill)
{
    if (readerSource == nullptr)
    {
        bufferToFill.clearActiveBufferRegion();
        return;
    }
    transportSource.getNextAudioBlock (bufferToFill);
}

void AudioEngine::releaseResources()
{
    transportSource.releaseResources();
}
