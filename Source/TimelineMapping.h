#pragma once

#include <juce_core/juce_core.h>

// Centralizes the conversion between project-timeline seconds and horizontal
// pixel position, so every waveform row maps the same x-coordinate to the
// same project time. Pure functions only — no state, no class.
namespace TimelineMapping
{
    inline float secondsToX (double seconds, double projectDurationSeconds, int width)
    {
        if (projectDurationSeconds <= 0.0)
            return 0.0f;

        double ratio = juce::jlimit (0.0, 1.0, seconds / projectDurationSeconds);
        return (float) (ratio * (double) width);
    }

    inline double xToSeconds (int x, int width, double projectDurationSeconds)
    {
        if (width <= 0 || projectDurationSeconds <= 0.0)
            return 0.0;

        double ratio = juce::jlimit (0.0, 1.0, (double) x / (double) width);
        return ratio * projectDurationSeconds;
    }
}
