#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_basics/juce_gui_basics.h>

// Displays the waveform of a loaded audio file with a playhead, and turns
// mouse clicks into seek requests. Does not talk to AudioEngine directly —
// the owner supplies the audio file/duration and receives seek requests via
// the onSeek callback.
//
// Distinguishes two durations: this row's own audio/source duration (how
// much of the row width the waveform thumbnail occupies) and the shared
// project/timeline duration (what the row's full width, playhead position,
// and click-to-seek are scaled against) — see TimelineMapping.h.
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

    // The shared project timeline duration (seconds), distinct from this
    // row's own audio duration. Every row must be given the same value so
    // that a given x-coordinate means the same project time everywhere.
    void setProjectDuration (double seconds);

    // Updates the playhead position, in project-timeline seconds.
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

    double durationSeconds { 0.0 };        // this row's own audio/source duration
    double projectDurationSeconds { 0.0 }; // shared project timeline duration
    double playheadSeconds { 0.0 };        // in project-timeline seconds

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveformDisplay)
};
