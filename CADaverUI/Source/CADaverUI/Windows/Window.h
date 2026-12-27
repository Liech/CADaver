#pragma once

#include "Polyglot/Node.h"

#include <functional>
#include <string>

class Defer;
class GatedDatabase;
class ProjectReadView;
class Windows;

// Base class for UI windows managed by the application.
class Window
{
  public:
    Window();
    virtual ~Window();

    void setInput(GatedDatabase& gatedDatabaseInput, Defer& deferInput, Windows& windowsInput);

    virtual std::string getType() const        = 0;
    virtual std::string getDescription() const = 0;
    virtual void        render()               = 0;

    bool isOpen() const;
    void open();
    void close();
    bool consumeFocus();
    void handleEscapeClose();

  protected:
    const ProjectReadView* getReadView() const;
    void                   enqueueCommand(const Polyglot::Node& command) const;
    void                   deferCommand(const Polyglot::Node& command, std::function<void(const Polyglot::Node&)> onResult) const;
    bool                   beginWindow(const char* title, int flags = 0);

    bool           hasGatedDatabase() const;
    bool           hasDefer() const;
    bool           hasWindows() const;
    GatedDatabase& getGatedDatabase() const;
    Defer&         getDefer() const;
    Windows&       getWindows() const;

  private:
    GatedDatabase* gatedDatabase = nullptr;
    Defer*         defer         = nullptr;
    Windows*       windows       = nullptr;
    bool           openState     = false;
    bool           shouldFocus   = false;
};
