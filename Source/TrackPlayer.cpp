#include "TrackPlayer.h"

TrackPlayer::TrackPlayer (const juce::Uuid& trackId)
    : id (trackId)
{
}

TrackPlayer::~TrackPlayer()
{
    transportSource.setSource (nullptr);
}

juce::Uuid TrackPlayer::getTrackId() const { return id; }

bool TrackPlayer::loadFile (const juce::File& file, juce::AudioFormatManager& formatManager,
                            juce::String& errorMessage)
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

    fileDuration = static_cast<double> (reader->lengthInSamples) / reader->sampleRate;

    readerSource = std::move (newReaderSource);
    return true;
}

void TrackPlayer::play()
{
    if (readerSource != nullptr)
        transportSource.start();
}

void TrackPlayer::stop()
{
    transportSource.stop();
}

bool TrackPlayer::isFileLoaded() const { return readerSource != nullptr; }
double TrackPlayer::getDuration() const { return fileDuration; }

void TrackPlayer::setPosition (double seconds)
{
    if (readerSource == nullptr)
        return;

    transportSource.setPosition (juce::jmax (0.0, seconds));
}

void  TrackPlayer::setGain (float gain) { transportSource.setGain (gain); }
float TrackPlayer::getGain() const      { return transportSource.getGain(); }

void TrackPlayer::prepareToPlay (int samplesPerBlockExpected, double sampleRate)
{
    transportSource.prepareToPlay (samplesPerBlockExpected, sampleRate);
}

void TrackPlayer::getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill)
{
    if (readerSource == nullptr)
    {
        bufferToFill.clearActiveBufferRegion();
        return;
    }
    transportSource.getNextAudioBlock (bufferToFill);
}

void TrackPlayer::releaseResources()
{
    transportSource.releaseResources();
}
