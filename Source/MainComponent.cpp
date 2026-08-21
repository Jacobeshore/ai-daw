#include "MainComponent.h"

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
    addAndMakeVisible (loadButton);
    addAndMakeVisible (playButton);
    addAndMakeVisible (stopButton);
    addAndMakeVisible (trackComponent);
    addAndMakeVisible (waveformDisplay);
    addAndMakeVisible (positionLabel);
    addAndMakeVisible (filenameLabel);
    addAndMakeVisible (durationLabel);
    addAndMakeVisible (sampleRateLabel);
    addAndMakeVisible (channelsLabel);

    loadButton.onClick = [this] { loadAudio(); };
    playButton.onClick = [this] { engine.play(); };
    stopButton.onClick = [this] { engine.stop(); };

    waveformDisplay.onSeek = [this] (double seconds) { engine.setPosition (seconds); };

    trackComponent.onVolumeChanged = [this] (float volume)
    {
        track.setVolume (volume);
        updateEngineGain();
    };
    trackComponent.onPanChanged = [this] (float pan)
    {
        track.setPan (pan);
    };
    trackComponent.onMuteToggled = [this] (bool shouldBeMuted)
    {
        track.setMuted (shouldBeMuted);
        updateEngineGain();
    };
    trackComponent.onSoloToggled = [this] (bool shouldBeSoloed)
    {
        track.setSoloed (shouldBeSoloed);
    };

    syncTrackComponentFromTrack();
    updateEngineGain();

    playButton.setEnabled (false);
    stopButton.setEnabled (false);

    auto setupLabel = [] (juce::Label& label, const juce::String& text)
    {
        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centredLeft);
        label.setFont (juce::Font (15.0f));
    };

    setupLabel (positionLabel,   "00:00.000 / 00:00.000");
    setupLabel (filenameLabel,   "Filename: —");
    setupLabel (durationLabel,   "Duration: —");
    setupLabel (sampleRateLabel, "Sample Rate: —");
    setupLabel (channelsLabel,   "Channels: —");

    setSize (560, 540);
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
    loadButton .setBounds (buttonRow.removeFromLeft (120));
    buttonRow.removeFromLeft (10);
    playButton .setBounds (buttonRow.removeFromLeft (80));
    buttonRow.removeFromLeft (10);
    stopButton .setBounds (buttonRow.removeFromLeft (80));

    area.removeFromTop (20);

    trackComponent.setBounds (area.removeFromTop (110));

    area.removeFromTop (20);

    waveformDisplay.setBounds (area.removeFromTop (140));

    area.removeFromTop (10);
    positionLabel.setBounds (area.removeFromTop (24));

    area.removeFromTop (10);

    const int rowH = 28;
    filenameLabel  .setBounds (area.removeFromTop (rowH));
    durationLabel  .setBounds (area.removeFromTop (rowH));
    sampleRateLabel.setBounds (area.removeFromTop (rowH));
    channelsLabel  .setBounds (area.removeFromTop (rowH));
}

void MainComponent::timerCallback()
{
    bool loaded = engine.isFileLoaded();
    playButton.setEnabled (loaded);
    stopButton.setEnabled (loaded && engine.isPlaying());

    if (! loaded)
        return;

    double position = engine.getCurrentPosition();
    double duration  = engine.getDuration();

    // If playback just ran to completion, snap the position (and therefore
    // the playhead) back to the start rather than leaving it sitting at
    // the end until the next Play press.
    if (! engine.isPlaying() && duration > 0.0 && position >= duration)
    {
        engine.setPosition (0.0);
        position = 0.0;
    }

    waveformDisplay.setPlayheadPosition (position);

    positionLabel.setText (formatTime (position) + " / " + formatTime (duration),
                           juce::dontSendNotification);
}

void MainComponent::loadAudio()
{
    fileChooser = std::make_unique<juce::FileChooser> (
        "Select a WAV or AIFF file",
        juce::File::getSpecialLocation (juce::File::userHomeDirectory),
        "*.wav;*.aif;*.aiff");

    fileChooser->launchAsync (juce::FileBrowserComponent::openMode |
                              juce::FileBrowserComponent::canSelectFiles,
        [this] (const juce::FileChooser& fc)
        {
            auto result = fc.getResult();
            if (result.existsAsFile())
            {
                juce::String errorMessage;
                if (engine.loadFile (result, errorMessage))
                {
                    track.setSourceFile (result);
                    track.setName (result.getFileNameWithoutExtension());

                    updateInfoLabels();
                    syncTrackComponentFromTrack();
                    updateEngineGain();
                    waveformDisplay.setAudioFile (result, engine.getDuration());
                }
                else
                    juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                           "Load Failed", errorMessage);
            }
        });
}

void MainComponent::updateInfoLabels()
{
    auto fmt = [] (double seconds) -> juce::String
    {
        int m = static_cast<int> (seconds) / 60;
        double s = seconds - m * 60.0;
        return juce::String (m) + "m " + juce::String (s, 2) + "s";
    };

    filenameLabel  .setText ("Filename: "    + engine.getFilename(),                      juce::dontSendNotification);
    durationLabel  .setText ("Duration: "    + fmt (engine.getDuration()),                juce::dontSendNotification);
    sampleRateLabel.setText ("Sample Rate: " + juce::String (engine.getSampleRate()) + " Hz", juce::dontSendNotification);
    channelsLabel  .setText ("Channels: "    + juce::String (engine.getNumChannels()),    juce::dontSendNotification);
}

void MainComponent::updateEngineGain()
{
    engine.setGain (track.isMuted() ? 0.0f : track.getVolume());
}

void MainComponent::syncTrackComponentFromTrack()
{
    trackComponent.setTrackName (track.getName());
    trackComponent.setVolume (track.getVolume());
    trackComponent.setPan (track.getPan());
    trackComponent.setMuted (track.isMuted());
    trackComponent.setSoloed (track.isSoloed());
}
