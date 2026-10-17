#include "MainComponent.h"
#include "Clip.h"

namespace
{
    // Formats seconds as mm:ss.mmm, e.g. 00:32.481
    juce::String formatTime (double seconds)
    {
        if (seconds < 0.0)
            seconds = 0.0;

        int totalMillis = juce::roundToInt (seconds * 1000.0);
        int minutes = totalMillis / 60000;
        int secs    = (totalMillis / 1000) % 60;
        int millis  = totalMillis % 1000;

        return juce::String::formatted ("%02d:%02d.%03d", minutes, secs, millis);
    }
}

MainComponent::MainComponent()
{
    addAndMakeVisible (addTrackButton);
    addAndMakeVisible (playButton);
    addAndMakeVisible (stopButton);
    addAndMakeVisible (positionLabel);

    addTrackButton.onClick = [this] { addTrack(); };
    playButton.onClick     = [this] { engine.play(); };
    stopButton.onClick     = [this] { engine.stop(); };

    positionLabel.setText ("00:00.000 / 00:00.000", juce::dontSendNotification);
    positionLabel.setJustificationType (juce::Justification::centredLeft);
    positionLabel.setFont (juce::Font (15.0f));

    updateTransportButtons();

    setSize (700, 640);
    setAudioChannels (0, 2);

    startTimerHz (30);
}

MainComponent::~MainComponent()
{
    stopTimer();
    shutdownAudio();
}

void MainComponent::prepareToPlay (int samplesPerBlockExpected, double sampleRate)
{
    engine.prepareToPlay (samplesPerBlockExpected, sampleRate);
}

void MainComponent::getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill)
{
    engine.getNextAudioBlock (bufferToFill);
}

void MainComponent::releaseResources()
{
    engine.releaseResources();
}

void MainComponent::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void MainComponent::resized()
{
    auto area = getLocalBounds().reduced (20);

    auto buttonRow = area.removeFromTop (40);
    addTrackButton.setBounds (buttonRow.removeFromLeft (120));
    buttonRow.removeFromLeft (10);
    playButton.setBounds (buttonRow.removeFromLeft (80));
    buttonRow.removeFromLeft (10);
    stopButton.setBounds (buttonRow.removeFromLeft (80));

    area.removeFromTop (20);
    positionLabel.setBounds (area.removeFromTop (24));

    area.removeFromTop (10);

    const int trackComponentHeight = 100;
    const int waveformHeight       = 80;
    const int rowInnerGap          = 8;
    const int rowSpacing           = 16;

    for (auto* row : tracks)
    {
        auto rowArea = area.removeFromTop (trackComponentHeight + rowInnerGap + waveformHeight);
        row->trackComponent->setBounds (rowArea.removeFromTop (trackComponentHeight));
        rowArea.removeFromTop (rowInnerGap);
        row->waveformDisplay->setBounds (rowArea);

        area.removeFromTop (rowSpacing);
    }
}

void MainComponent::timerCallback()
{
    updateTransportButtons();

    if (tracks.isEmpty())
        return;

    double position = engine.getProjectPosition();
    double duration  = engine.getProjectDuration();

    // If the project just ran to completion, snap the shared position (and
    // therefore every playhead) back to the start rather than leaving it
    // sitting at the end until the next Play press. Mirrors the single-track
    // v0.0.4 behavior, now applied at the project level.
    if (! engine.isProjectPlaying() && duration > 0.0 && position >= duration)
    {
        engine.setProjectPosition (0.0);
        position = 0.0;
    }

    for (auto* row : tracks)
        row->waveformDisplay->setPlayheadPosition (position);

    positionLabel.setText (formatTime (position) + " / " + formatTime (duration),
                           juce::dontSendNotification);
}

void MainComponent::addTrack()
{
    // Defensive — the button is disabled while playing, but guard here too
    // since loading is only safe while the project transport is stopped.
    if (engine.isProjectPlaying())
        return;

    fileChooser = std::make_unique<juce::FileChooser> (
        "Select a WAV or AIFF file",
        juce::File::getSpecialLocation (juce::File::userHomeDirectory),
        "*.wav;*.aif;*.aiff");

    fileChooser->launchAsync (juce::FileBrowserComponent::openMode |
                              juce::FileBrowserComponent::canSelectFiles,
        [this] (const juce::FileChooser& fc)
        {
            auto result = fc.getResult();
            if (! result.existsAsFile())
                return;

            auto* row = tracks.add (new TrackRow());
            juce::Uuid trackId = row->track.getId();

            juce::String errorMessage;
            if (! engine.loadTrack (trackId, result, errorMessage))
            {
                tracks.removeObject (row);
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                       "Load Failed", errorMessage);
                return;
            }

            // v0.0.6: one clip per track, spanning the whole file from
            // project time 0. No UI to place or trim it yet.
            Clip clip { juce::Uuid(), result, 0.0, 0.0, engine.getTrackDuration (trackId) };
            row->track.setClip (std::move (clip));
            row->track.setName (result.getFileNameWithoutExtension());

            row->trackComponent  = std::make_unique<TrackComponent>();
            row->waveformDisplay = std::make_unique<WaveformDisplay>();

            addAndMakeVisible (*row->trackComponent);
            addAndMakeVisible (*row->waveformDisplay);

            wireTrackRowCallbacks (*row, trackId);

            row->trackComponent->setTrackName (row->track.getName());
            row->trackComponent->setVolume (row->track.getVolume());
            row->trackComponent->setPan (row->track.getPan());
            row->trackComponent->setMuted (row->track.isMuted());
            row->trackComponent->setSoloed (row->track.isSoloed());

            row->waveformDisplay->setAudioFile (result, engine.getTrackDuration (trackId));

            refreshAllWaveformProjectDurations();
            recomputeAllTrackGains();
            updateTransportButtons();
            resized();
        });
}

void MainComponent::wireTrackRowCallbacks (TrackRow& row, const juce::Uuid& trackId)
{
    row.waveformDisplay->onSeek = [this] (double seconds)
    {
        engine.setProjectPosition (seconds);
    };

    // Callbacks capture the stable track id, not a raw row pointer or index,
    // and re-resolve the row at call time via findRowById.
    row.trackComponent->onVolumeChanged = [this, trackId] (float volume)
    {
        if (auto* r = findRowById (trackId))
            r->track.setVolume (volume);
        recomputeAllTrackGains();
    };
    row.trackComponent->onPanChanged = [this, trackId] (float pan)
    {
        if (auto* r = findRowById (trackId))
            r->track.setPan (pan);
    };
    row.trackComponent->onMuteToggled = [this, trackId] (bool shouldBeMuted)
    {
        if (auto* r = findRowById (trackId))
            r->track.setMuted (shouldBeMuted);
        recomputeAllTrackGains();
    };
    row.trackComponent->onSoloToggled = [this, trackId] (bool shouldBeSoloed)
    {
        if (auto* r = findRowById (trackId))
            r->track.setSoloed (shouldBeSoloed);
        recomputeAllTrackGains();
    };
}

void MainComponent::recomputeAllTrackGains()
{
    bool anySoloed = false;
    for (auto* row : tracks)
    {
        if (row->track.isSoloed())
        {
            anySoloed = true;
            break;
        }
    }

    for (auto* row : tracks)
    {
        float gain;

        if (anySoloed)
            gain = (row->track.isSoloed() && ! row->track.isMuted()) ? row->track.getVolume() : 0.0f;
        else
            gain = row->track.isMuted() ? 0.0f : row->track.getVolume();

        engine.setTrackGain (row->track.getId(), gain);
    }
}

void MainComponent::refreshAllWaveformProjectDurations()
{
    double projectDuration = engine.getProjectDuration();
    for (auto* row : tracks)
        row->waveformDisplay->setProjectDuration (projectDuration);
}

void MainComponent::updateTransportButtons()
{
    bool anyLoaded = ! tracks.isEmpty();
    bool playing   = engine.isProjectPlaying();

    // Track add/remove/replace is only permitted while the project is
    // stopped (see AudioEngine::loadTrack).
    addTrackButton.setEnabled (! playing);
    playButton.setEnabled (anyLoaded);
    stopButton.setEnabled (anyLoaded && playing);
}

MainComponent::TrackRow* MainComponent::findRowById (const juce::Uuid& id)
{
    for (auto* row : tracks)
        if (row->track.getId() == id)
            return row;

    return nullptr;
}
