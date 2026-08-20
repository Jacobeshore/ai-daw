#include "WaveformDisplay.h"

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
    thumbnail.drawChannels (g, bounds, 0.0, thumbnail.getTotalLength(), 1.0f);

    if (durationSeconds > 0.0)
    {
        auto x = juce::jmap (playheadSeconds, 0.0, durationSeconds,
                             (double) bounds.getX(), (double) bounds.getRight());
        x = juce::jlimit ((double) bounds.getX(), (double) bounds.getRight(), x);

        g.setColour (juce::Colours::red);
        g.drawLine ((float) x, (float) bounds.getY(), (float) x, (float) bounds.getBottom(), 2.0f);
    }
}

void WaveformDisplay::mouseDown (const juce::MouseEvent& e)
{
    if (durationSeconds <= 0.0 || onSeek == nullptr)
        return;

    auto bounds = getLocalBounds();
    if (bounds.getWidth() <= 0)
        return;

    auto ratio = (double) (e.x - bounds.getX()) / (double) bounds.getWidth();
    ratio = juce::jlimit (0.0, 1.0, ratio);

    onSeek (ratio * durationSeconds);
}

void WaveformDisplay::changeListenerCallback (juce::ChangeBroadcaster*)
{
    repaint();
}
