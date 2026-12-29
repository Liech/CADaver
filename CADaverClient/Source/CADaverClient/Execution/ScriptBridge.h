#pragma once

#include <functional>
#include <future>
#include <memory>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

namespace Polyglot
{
    class Engine;
    class Node;
}

class CadaverClient;

// Bridges command enqueueing and read-only toAPI() access to Polyglot engines under a single 'cadaver' root object.
class ScriptBridge final
{
  public:
    ScriptBridge();
    virtual ~ScriptBridge();

    void bind(Polyglot::Engine& engine, CadaverClient& client, std::function<bool()> isCanceled = nullptr);
    void execute(Polyglot::Engine& engine, CadaverClient& client, const std::string& script, std::function<bool()> isCanceled = nullptr);

  private:
    static std::function<void()> bindInternal(Polyglot::Engine& engine, CadaverClient& client, std::function<bool()> isCanceled);
    static Polyglot::Node        wrapWithWait(const Polyglot::Node& node, CadaverClient& client, const std::function<void()>& flushPending);
    static std::function<void()> makeFlushPending(CadaverClient& client, const std::shared_ptr<std::vector<std::future<void>>>& pendingFutures, const std::function<bool()>& isCanceled);
};
