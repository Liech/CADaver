#pragma once

#include <nlohmann/json.hpp>
#include <string>

namespace Polyglot
{
    class Engine;
    class Node;
}

class CadaverClient;
class CommandSequencer;

// Bridges command enqueueing and read-only toAPI() access to Polyglot engines under a single 'cadaver' root object.
class ScriptBridge
{
  public:
    ScriptBridge();
    virtual ~ScriptBridge();

    void bind(Polyglot::Engine& engine, CadaverClient& client);
    void execute(Polyglot::Engine& engine, CadaverClient& client, const std::string& script);

  private:
    static Polyglot::Node wrapWithWait(const Polyglot::Node& node, CommandSequencer& sequencer);
};
