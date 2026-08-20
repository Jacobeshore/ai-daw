#include "MainComponent.h"

MainComponent::MainComponent()
{
    addAndMakeVisible (loadButton);
    addAndMakeVisible (playButton);
    addAndMakeVisible (stopButton);
    addAndMakeVisible (filenameLabel);
    addAndMakeVisible (durationLabel);
    addAndMakeVisible (sampleRateLabel);
    addAndMakeVisible (channelsLabel);

    loadButton.onClick = [this] { loadAudio(); };
    playButton.onClick = [this] { engine.play(); };
    stopButton.onClick = [this] { engine.stop(); };

    playButton.setEnabled (false);
    stopButton.setEnabled (false);

    auto setupLabel = [] (juce::Label& label, const juce::String& text)
    {
        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centredLeft);
        label.setFont (juce::Font (15.0f));
    };

    setupLabel (filenameLabel,   "Filename: —");
    setupLabel (durationLabel,   "Duration: —");
    setupLabel (sampleRateLabel, "Sample Rate: —");
    setupLabel (channelsLabel,   "Channels: —");

    setSize (480, 300);
    setAudioChannels (0, 2);

    startTimerHz (10);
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
                    updateInfoLabels();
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
