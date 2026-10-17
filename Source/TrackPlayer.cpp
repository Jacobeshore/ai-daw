#include "TrackPlayer.h"
#include <algorithm>
#include <cmath>

TrackPlayer::TrackPlayer (const juce::Uuid& trackId, const std::atomic<int64_t>* projectClock)
    : id (trackId), projectClockSamples (projectClock)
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
    auto* baseReader = formatManager.createReaderFor (file);
    if (baseReader == nullptr)
    {
        errorMessage = "Could not read file: unsupported format or corrupt file.";
        return false;
    }

    const double sourceSampleRate = baseReader->sampleRate;

    // v0.0.6: every clip spans the whole file from project time 0. The
    // AudioSubsectionReader still wraps it so the bounded-source chain is in
    // place for later milestones that place/trim clips.
    const double sourceOffsetSeconds = 0.0;
    const double clipDuration = sourceSampleRate > 0.0
        ? static_cast<double> (baseReader->lengthInSamples) / sourceSampleRate
        : 0.0;

    const auto offsetSamplesInSourceFile =
        static_cast<juce::int64> (std::llround (sourceOffsetSeconds * sourceSampleRate));
    const auto lengthSamplesInSourceFile =
        static_cast<juce::int64> (std::llround (clipDuration * sourceSampleRate));

    auto* subsectionReader = new juce::AudioSubsectionReader (baseReader,
                                                              offsetSamplesInSourceFile,
                                                              lengthSamplesInSourceFile,
                                                              /*deleteSourceWhenDeleted*/ true);

    auto newReaderSource = std::make_unique<juce::AudioFormatReaderSource> (
        subsectionReader, /*deleteReaderWhenThisIsDeleted*/ true);

    transportSource.stop();
    transportSource.setSource (nullptr);
    readerSource.reset();

    // Pass the source's native sample rate so AudioTransportSource resamples.
    transportSource.setSource (newReaderSource.get(), 0, nullptr, subsectionReader->sampleRate);

    clipStartSeconds    = 0.0;
    clipDurationSeconds = clipDuration;

    readerSource = std::move (newReaderSource);

    recomputeClipSampleWindow();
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
double TrackPlayer::getDuration() const { return clipDurationSeconds; }
double TrackPlayer::getProjectEndSeconds() const { return clipStartSeconds + clipDurationSeconds; }

void TrackPlayer::setPosition (double projectSeconds)
{
    if (readerSource == nullptr)
        return;

    transportSource.setPosition (
        juce::jlimit (0.0, clipDurationSeconds, projectSeconds - clipStartSeconds));
}

void  TrackPlayer::setGain (float gain) { transportSource.setGain (gain); }
float TrackPlayer::getGain() const      { return transportSource.getGain(); }

void TrackPlayer::prepareToPlay (int samplesPerBlockExpected, double sampleRate)
{
    deviceSampleRate = sampleRate;
    recomputeClipSampleWindow();
    transportSource.prepareToPlay (samplesPerBlockExpected, sampleRate);
}

void TrackPlayer::getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill)
{
    bufferToFill.clearActiveBufferRegion();

    if (readerSource == nullptr || projectClockSamples == nullptr)
        return;

    // Contract with AudioEngine: while the mixer pulls this block,
    // projectPositionSamples still holds the block's start sample (it is
    // advanced only after the mixer returns).
    const int64_t blockStart = projectClockSamples->load (std::memory_order_relaxed);
    const int64_t blockEnd   = blockStart + bufferToFill.numSamples;

    const int64_t overlapStart = std::max (blockStart, clipStartSampleProject);
    const int64_t overlapEnd   = std::min (blockEnd,   clipEndSampleProject);

    if (overlapEnd > overlapStart)
    {
        // Render only the overlapping slice of the existing buffer. Outside
        // the clip window we do not pull the transport at all, so its
        // position stays frozen until the playhead reaches the clip.
        juce::AudioSourceChannelInfo sub (bufferToFill.buffer,
                                          bufferToFill.startSample + static_cast<int> (overlapStart - blockStart),
                                          static_cast<int> (overlapEnd - overlapStart));
        transportSource.getNextAudioBlock (sub);
    }
}

void TrackPlayer::releaseResources()
{
    transportSource.releaseResources();
}

void TrackPlayer::recomputeClipSampleWindow()
{
    if (deviceSampleRate > 0.0)
    {
        clipStartSampleProject =
            static_cast<int64_t> (std::llround (clipStartSeconds * deviceSampleRate));
        clipEndSampleProject = clipStartSampleProject
            + static_cast<int64_t> (std::llround (clipDurationSeconds * deviceSampleRate));
    }
    else
    {
        clipStartSampleProject = 0;
        clipEndSampleProject   = 0;
    }
}
