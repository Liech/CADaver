#include "Windows/Window.h"

#include "CADaverClient/Execution/Defer.h"
#include "CADaverClient/Execution/FrameCommandQueue.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Windows.h"

#include <cassert>
#include <imgui.h>

Window::Window() {}

Window::~Window() {}

void Window::setInput(GatedDatabase& gatedDatabaseInput, Defer& deferInput, Windows& windowsInput)
{
    gatedDatabase = &gatedDatabaseInput;
    defer         = &deferInput;
    windows       = &windowsInput;
}

bool Window::isOpen() const
{
    return openState;
}

void Window::open()
{
    openState   = true;
    shouldFocus = true;
}

void Window::close()
{
    openState   = false;
    shouldFocus = false;
}

bool Window::consumeFocus()
{
    if (shouldFocus)
    {
        shouldFocus = false;
        return true;
    }
    return false;
}

void Window::handleEscapeClose()
{
    if (openState && ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && ImGui::IsKeyPressed(ImGuiKey_Escape))
    {
        close();
    }
}

const ProjectReadView* Window::getReadView() const
{
    return windows ? windows->getReadView() : nullptr;
}

void Window::enqueueCommand(const Polyglot::Node& command) const
{
    if (windows && windows->getCommandQueue())
    {
        windows->getCommandQueue()->enqueue(command);
        return;
    }

    if (defer && gatedDatabase)
    {
        GatedDatabase* targetDatabase = gatedDatabase;
        defer->defer([targetDatabase, command]() { targetDatabase->execute(command); });
    }
}

void Window::deferCommand(const Polyglot::Node& command, std::function<void(const Polyglot::Node&)> onResult) const
{
    if (!defer || !gatedDatabase)
    {
        return;
    }

    GatedDatabase* targetDatabase = gatedDatabase;
    defer->defer(
      [targetDatabase, command, onResult]()
      {
          Polyglot::Node result = targetDatabase->execute(command);
          if (onResult)
          {
              onResult(result);
          }
      });
}

bool Window::beginWindow(const char* title, int flags)
{
    return ImGui::Begin(title, &openState, static_cast<ImGuiWindowFlags>(flags));
}

bool Window::hasGatedDatabase() const
{
    return gatedDatabase != nullptr;
}

bool Window::hasDefer() const
{
    return defer != nullptr;
}

bool Window::hasWindows() const
{
    return windows != nullptr;
}

GatedDatabase& Window::getGatedDatabase() const
{
    assert(gatedDatabase != nullptr);
    return *gatedDatabase;
}

Defer& Window::getDefer() const
{
    assert(defer != nullptr);
    return *defer;
}

Windows& Window::getWindows() const
{
    assert(windows != nullptr);
    return *windows;
}
