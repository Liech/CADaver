#pragma once

#include <chrono>
#include <cstddef>
#include <memory>

class GatedDatabase;

// Tracks the executed command rate (commands per second) on a GatedDatabase via its execution callback.
class CommandRateCounter final
{
  public:
    CommandRateCounter();
    virtual ~CommandRateCounter();

    void   attach(GatedDatabase& gatedDatabase);
    void   update();
    double getCommandsPerSecond() const;

  private:
    std::shared_ptr<size_t>               totalCount;
    std::chrono::steady_clock::time_point lastSampleTime;
    size_t                                lastSampleCount   = 0;
    double                                commandsPerSecond = 0.0;
    bool                                  hasSample         = false;
};
