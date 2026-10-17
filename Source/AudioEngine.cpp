#include "AudioEngine.h"
#include <cmath>

AudioEngine::AudioEngine()
{
    formatManager.registerBasicFormats();
}

AudioEngine::~AudioEngine()
{
    mixer.removeAllInputs();
}

bool AudioEngine::loadTrack (const juce::Uuid& trackId, const juce::File& file, juce::String& errorMessage)
{
    if (projectPlaying.load (std::memory_order_relaxed))
    {
        errorMessage = "Cannot load audio while the project is playing.";
        return false;
    }

    auto* existing = findTrackPlayer (trackId);
    std::unique_ptr<TrackPlayer> newPlayer;
    TrackPlayer* player = existing;

    if (player == nullptr)
    {
        newPlayer = std::make_unique<TrackPlayer> (trackId, &projectPositionSamples);
        player = newPlayer.get();
    }

    if (! player->loadFile (file, formatManager, errorMessage))
        return false;

    if (newPlayer != nullptr)
    {
        // AudioEngine owns TrackPlayer lifetime via trackPlayers; the mixer
        // must never delete it itself.
        mixer.addInputSource (newPlayer.get(), false);
        trackPlayers.push_back (std::move (newPlayer));
    }

    recomputeProjectDuration();
    return true;
}

void AudioEngine::play()
{
    if (trackPlayers.empty())
        return;

    if (projectPositionSamples.load (std::memory_order_relaxed) >=
        projectDurationSamples.load (std::memory_order_relaxed))
    {
        setProjectPosition (0.0);
    }

    for (auto& player : trackPlayers)
        player->play();

    projectPlaying.store (true, std::memory_order_relaxed);
}

void AudioEngine::stop()
{
    for (auto& player : trackPlayers)
        player->stop();

    projectPlaying.store (false, std::memory_order_relaxed);
}

bool AudioEngine::isProjectPlaying() const
{
    return projectPlaying.load (std::memory_order_relaxed);
}

double AudioEngine::getProjectPosition() const
{
    if (deviceSampleRate <= 0.0)
        return 0.0;

    return (double) projectPositionSamples.load (std::memory_order_relaxed) / deviceSampleRate;
}

void AudioEngine::setProjectPosition (double seconds)
{
    double duration = getProjectDuration();
    double clamped  = juce::jlimit (0.0, duration, seconds);

    if (deviceSampleRate > 0.0)
        projectPositionSamples.store ((int64_t) std::llround (clamped * deviceSampleRate),
                                       std::memory_order_relaxed);

    bool playing = projectPlaying.load (std::memory_order_relaxed);

    for (auto& player : trackPlayers)
    {
        player->setPosition (clamped);

        // A shorter track may have auto-stopped when it previously reached
        // its own EOF. Re-issuing play() (a no-op if already playing) is
        // what makes it audible again after a backward seek.
        if (playing)
            player->play();
    }
}

double AudioEngine::getProjectDuration() const
{
    if (deviceSampleRate <= 0.0)
        return 0.0;

    return (double) projectDurationSamples.load (std::memory_order_relaxed) / deviceSampleRate;
}

void AudioEngine::setTrackGain (const juce::Uuid& trackId, float gain)
{
    if (auto* player = findTrackPlayer (trackId))
        player->setGain (gain);
}

double AudioEngine::getTrackDuration (const juce::Uuid& trackId) const
{
    if (auto* player = findTrackPlayer (trackId))
        return player->getDuration();

    return 0.0;
}

void AudioEngine::prepareToPlay (int samplesPerBlockExpected, double sampleRate)
{
    deviceSampleRate = sampleRate;
    mixer.prepareToPlay (samplesPerBlockExpected, sampleRate);
    recomputeProjectDuration();
}

void AudioEngine::getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill)
{
    // Ordering contract: projectPositionSamples must still hold THIS block's
    // start sample while the mixer pulls each TrackPlayer, so each one can
    // place its clip against the project timeline. The fetch_add that
    // advances the clock below must stay after this call, never before it.
    mixer.getNextAudioBlock (bufferToFill);

    if (! projectPlaying.load (std::memory_order_relaxed))
        return;

    auto newPosition = projectPositionSamples.fetch_add (bufferToFill.numSamples,
                                                          std::memory_order_relaxed)
                        + bufferToFill.numSamples;
    auto duration = projectDurationSamples.load (std::memory_order_relaxed);

    if (newPosition >= duration)
    {
        // Reached the end of the project. Only atomic state is touched here
        // — no TrackPlayer/transport stop() calls, no allocation, no UI.
        // Each TrackPlayer's own AudioTransportSource has already (or is
        // about to) silence itself via its existing internal EOF handling
        // as the mixer pulled its block above. The message-thread timer
        // observes projectPlaying becoming false and performs any further
        // reset needed for the next Play.
        projectPositionSamples.store (duration, std::memory_order_relaxed);
        projectPlaying.store (false, std::memory_order_relaxed);
    }
}

void AudioEngine::releaseResources()
{
    mixer.releaseResources();
}

TrackPlayer* AudioEngine::findTrackPlayer (const juce::Uuid& trackId)
{
    for (auto& player : trackPlayers)
        if (player->getTrackId() == trackId)
            return player.get();

    return nullptr;
}

const TrackPlayer* AudioEngine::findTrackPlayer (const juce::Uuid& trackId) const
{
    for (auto& player : trackPlayers)
        if (player->getTrackId() == trackId)
            return player.get();

    return nullptr;
}

void AudioEngine::recomputeProjectDuration()
{
    double maxDuration = 0.0;
    for (auto& player : trackPlayers)
        maxDuration = juce::jmax (maxDuration, player->getProjectEndSeconds());

    if (deviceSampleRate > 0.0)
        projectDurationSamples.store ((int64_t) std::llround (maxDuration * deviceSampleRate),
                                       std::memory_order_relaxed);
}
