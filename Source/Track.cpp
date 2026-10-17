#include "Track.h"

Track::Track()
    : id (juce::Uuid())
{
}

juce::Uuid Track::getId() const { return id; }

juce::String Track::getName() const               { return name; }
void         Track::setName (const juce::String& newName) { name = newName; }

bool Track::hasClip() const                        { return clip.has_value(); }
const std::optional<Clip>& Track::getClip() const  { return clip; }
void Track::setClip (Clip newClip)                 { clip = std::move (newClip); }
void Track::clearClip()                            { clip.reset(); }

float Track::getVolume() const        { return volume; }
void  Track::setVolume (float newVolume) { volume = newVolume; }

float Track::getPan() const           { return pan; }
void  Track::setPan (float newPan)    { pan = newPan; }

bool Track::isMuted() const           { return muted; }
void Track::setMuted (bool shouldBeMuted) { muted = shouldBeMuted; }

bool Track::isSoloed() const          { return soloed; }
void Track::setSoloed (bool shouldBeSoloed) { soloed = shouldBeSoloed; }
