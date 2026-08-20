#include "Track.h"

Track::Track()
    : id (juce::Uuid())
{
}

juce::Uuid Track::getId() const { return id; }

juce::String Track::getName() const               { return name; }
void         Track::setName (const juce::String& newName) { name = newName; }

juce::File Track::getSourceFile() const           { return sourceFile; }
void       Track::setSourceFile (const juce::File& file) { sourceFile = file; }

float Track::getVolume() const        { return volume; }
void  Track::setVolume (float newVolume) { volume = newVolume; }

float Track::getPan() const           { return pan; }
void  Track::setPan (float newPan)    { pan = newPan; }

bool Track::isMuted() const           { return muted; }
void Track::setMuted (bool shouldBeMuted) { muted = shouldBeMuted; }

bool Track::isSoloed() const          { return soloed; }
void Track::setSoloed (bool shouldBeSoloed) { soloed = shouldBeSoloed; }
