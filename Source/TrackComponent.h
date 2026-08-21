#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// Displays and edits controls for a single track (name, volume, pan, mute,
// solo). Holds no reference to Track or AudioEngine — the owner pushes state
// in via the setters below and receives user edits back via the callbacks.
class TrackComponent : public juce::Component
{
public:
    TrackComponent();
    ~TrackComponent() override;

    void setTrackName (const juce::String& name);
    void setVolume (float volume);
    void setPan (float pan);
    void setMuted (bool shouldBeMuted);
    void setSoloed (bool shouldBeSoloed);

    std::function<void (float)> onVolumeChanged;
    std::function<void (float)> onPanChanged;
    std::function<void (bool)>  onMuteToggled;
    std::function<void (bool)>  onSoloToggled;

    void resized() override;

private:
    juce::Label trackNameLabel;

    juce::TextButton muteButton { "Mute" };
    juce::TextButton soloButton { "Solo" };

    juce::Label volumeLabel;
    juce::Slider volumeSlider;

    juce::Label panLabel;
    juce::Slider panSlider;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TrackComponent)
};
