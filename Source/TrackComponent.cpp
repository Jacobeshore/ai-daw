#include "TrackComponent.h"

TrackComponent::TrackComponent()
{
    trackNameLabel.setJustificationType (juce::Justification::centredLeft);
    trackNameLabel.setFont (juce::Font (16.0f, juce::Font::bold));
    addAndMakeVisible (trackNameLabel);

    muteButton.setClickingTogglesState (true);
    muteButton.setColour (juce::TextButton::buttonOnColourId, juce::Colours::red);
    muteButton.onClick = [this] { if (onMuteToggled) onMuteToggled (muteButton.getToggleState()); };
    addAndMakeVisible (muteButton);

    soloButton.setClickingTogglesState (true);
    soloButton.setColour (juce::TextButton::buttonOnColourId, juce::Colours::yellow);
    soloButton.onClick = [this] { if (onSoloToggled) onSoloToggled (soloButton.getToggleState()); };
    addAndMakeVisible (soloButton);

    volumeLabel.setText ("Volume", juce::dontSendNotification);
    volumeLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (volumeLabel);

    volumeSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    volumeSlider.setRange (0.0, 1.0, 0.01);
    volumeSlider.setValue (1.0, juce::dontSendNotification);
    volumeSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 50, 20);
    volumeSlider.onValueChange = [this] { if (onVolumeChanged) onVolumeChanged ((float) volumeSlider.getValue()); };
    addAndMakeVisible (volumeSlider);

    panLabel.setText ("Pan", juce::dontSendNotification);
    panLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (panLabel);

    panSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    panSlider.setRange (-1.0, 1.0, 0.01);
    panSlider.setValue (0.0, juce::dontSendNotification);
    panSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 50, 20);
    panSlider.onValueChange = [this] { if (onPanChanged) onPanChanged ((float) panSlider.getValue()); };
    addAndMakeVisible (panSlider);
}

TrackComponent::~TrackComponent() = default;

void TrackComponent::setTrackName (const juce::String& name)
{
    trackNameLabel.setText (name, juce::dontSendNotification);
}

void TrackComponent::setVolume (float volume)
{
    volumeSlider.setValue (volume, juce::dontSendNotification);
}

void TrackComponent::setPan (float pan)
{
    panSlider.setValue (pan, juce::dontSendNotification);
}

void TrackComponent::setMuted (bool shouldBeMuted)
{
    muteButton.setToggleState (shouldBeMuted, juce::dontSendNotification);
}

void TrackComponent::setSoloed (bool shouldBeSoloed)
{
    soloButton.setToggleState (shouldBeSoloed, juce::dontSendNotification);
}

void TrackComponent::resized()
{
    auto area = getLocalBounds();

    auto topRow = area.removeFromTop (24);
    trackNameLabel.setBounds (topRow.removeFromLeft (200));

    area.removeFromTop (4);

    auto buttonRow = area.removeFromTop (28);
    muteButton.setBounds (buttonRow.removeFromLeft (60));
    buttonRow.removeFromLeft (6);
    soloButton.setBounds (buttonRow.removeFromLeft (60));

    area.removeFromTop (8);

    auto volumeRow = area.removeFromTop (24);
    volumeLabel.setBounds (volumeRow.removeFromLeft (50));
    volumeSlider.setBounds (volumeRow);

    area.removeFromTop (4);

    auto panRow = area.removeFromTop (24);
    panLabel.setBounds (panRow.removeFromLeft (50));
    panSlider.setBounds (panRow);
}
