#include "WaveformDisplay.h"
#include "TimelineMapping.h"

WaveformDisplay::WaveformDisplay()
{
    formatManager.registerBasicFormats();
    thumbnail.addChangeListener (this);
}

WaveformDisplay::~WaveformDisplay()
{
    thumbnail.removeChangeListener (this);
}

void WaveformDisplay::setAudioFile (const juce::File& file, double newDurationSeconds)
{
    thumbnail.setSource (new juce::FileInputSource (file));
    durationSeconds = newDurationSeconds;
    playheadSeconds = 0.0;
    repaint();
}

void WaveformDisplay::clear()
{
    thumbnail.clear();
    durationSeconds = 0.0;
    playheadSeconds = 0.0;
    repaint();
}

void WaveformDisplay::setProjectDuration (double seconds)
{
    if (juce::approximatelyEqual (seconds, projectDurationSeconds))
        return;

    projectDurationSeconds = seconds;
    repaint();
}

void WaveformDisplay::setPlayheadPosition (double seconds)
{
    if (juce::approximatelyEqual (seconds, playheadSeconds))
        return;

    playheadSeconds = seconds;
    repaint();
}

void WaveformDisplay::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds();

    g.setColour (juce::Colours::black);
    g.fillRect (bounds);

    if (thumbnail.getTotalLength() <= 0.0)
    {
        g.setColour (juce::Colours::grey);
        g.drawFittedText ("No audio loaded", bounds, juce::Justification::centred, 1);
        return;
    }

    g.setColour (juce::Colours::lightblue);

    // The waveform thumbnail represents only this row's own source audio,
    // but its drawn width is scaled against the shared project duration —
    // e.g. a 30s source in a 60s project occupies the first half of the row.
    int waveformWidth = projectDurationSeconds > 0.0
        ? (int) TimelineMapping::secondsToX (durationSeconds, projectDurationSeconds, bounds.getWidth())
        : bounds.getWidth();

    thumbnail.drawChannels (g, bounds.withWidth (waveformWidth), 0.0, thumbnail.getTotalLength(), 1.0f);

    if (projectDurationSeconds > 0.0)
    {
        float x = (float) bounds.getX()
                + TimelineMapping::secondsToX (playheadSeconds, projectDurationSeconds, bounds.getWidth());
        x = juce::jlimit ((float) bounds.getX(), (float) bounds.getRight(), x);

        g.setColour (juce::Colours::red);
        g.drawLine (x, (float) bounds.getY(), x, (float) bounds.getBottom(), 2.0f);
    }
}

void WaveformDisplay::mouseDown (const juce::MouseEvent& e)
{
    if (projectDurationSeconds <= 0.0 || onSeek == nullptr)
        return;

    auto bounds = getLocalBounds();
    if (bounds.getWidth() <= 0)
        return;

    double seconds = TimelineMapping::xToSeconds (e.x - bounds.getX(), bounds.getWidth(), projectDurationSeconds);
    onSeek (seconds);
}

void WaveformDisplay::changeListenerCallback (juce::ChangeBroadcaster*)
{
    repaint();
}
