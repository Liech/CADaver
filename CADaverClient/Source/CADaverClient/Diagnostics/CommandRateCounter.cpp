#include "CADaverClient/Diagnostics/CommandRateCounter.h"

#include "Core/Execution/GatedDatabase.h"

CommandRateCounter::CommandRateCounter()
  : totalCount(std::make_shared<size_t>(0))
{
}

CommandRateCounter::~CommandRateCounter() {}

void CommandRateCounter::attach(GatedDatabase& gatedDatabase)
{
    std::shared_ptr<size_t> counter = totalCount;
    gatedDatabase.setOnExecuteCommandCallback(
      [counter](const Polyglot::Node&) -> bool
      {
          (*counter)++;
          return true;
      });
}

void CommandRateCounter::update()
{
    std::chrono::steady_clock::time_point now     = std::chrono::steady_clock::now();
    size_t                                current = *totalCount;
    if (!hasSample)
    {
        lastSampleTime  = now;
        lastSampleCount = current;
        hasSample       = true;
        return;
    }

    double elapsed = std::chrono::duration<double>(now - lastSampleTime).count();
    if (elapsed >= 0.5)
    {
        size_t delta      = (current >= lastSampleCount) ? (current - lastSampleCount) : 0;
        commandsPerSecond = static_cast<double>(delta) / elapsed;
        lastSampleTime    = now;
        lastSampleCount   = current;
    }
}

double CommandRateCounter::getCommandsPerSecond() const
{
    return commandsPerSecond;
}
