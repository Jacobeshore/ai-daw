#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_basics/juce_gui_basics.h>

// Displays the waveform of a loaded audio file with a playhead, and turns
// mouse clicks into seek requests. Does not talk to AudioEngine directly —
// the owner supplies the audio file/duration and receives seek requests via
// the onSeek callback.
class WaveformDisplay : public juce::Component,
                        private juce::ChangeListener
{
public:
    WaveformDisplay();
    ~WaveformDisplay() override;

    // Loads (or reloads) the waveform for the given file. durationSeconds is
    // supplied by the caller (AudioEngine already knows it) rather than
    // re-derived here.
    void setAudioFile (const juce::File& file, double durationSeconds);

    // Clears back to the empty state.
    void clear();

    // Updates the playhead position (seconds from start of file).
    void setPlayheadPosition (double seconds);

    // Called with a seek target in seconds when the user clicks the waveform.
    std::function<void (double)> onSeek;

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;

private:
    void changeListenerCallback (juce::ChangeBroadcaster* source) override;

    juce::AudioFormatManager formatManager;
    juce::AudioThumbnailCache thumbnailCache { 1 };
    juce::AudioThumbnail thumbnail { 512, formatManager, thumbnailCache };

    double durationSeconds { 0.0 };
    double playheadSeconds { 0.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveformDisplay)
};
