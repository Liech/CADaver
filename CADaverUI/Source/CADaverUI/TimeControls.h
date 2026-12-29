#pragma once

#include "CADacomb/Core/Util/GUID.h"

class FrameCommandQueue;
class GatedDatabase;

// Renders a compact Play/Pause toggle button for stepping project time via mergeable StepTime commands.
class TimeControls final
{
  public:
    TimeControls();
    virtual ~TimeControls();

    void render(GatedDatabase& gatedDatabase, FrameCommandQueue& commandQueue);
    void toggle();
    void stop();

    bool isPlaying() const;

  private:
    void   renderIcon() const;
    double queryCurrentTime(GatedDatabase& gatedDatabase) const;

    bool           playing = false;
    CADacomb::GUID currentMergeGuid;
};
