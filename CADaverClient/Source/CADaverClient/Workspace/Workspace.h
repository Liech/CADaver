#pragma once

#include "CADaverClient/Workspace/Preferences/Preferences.h"
#include "CADaverClient/Workspace/Selection/Selection.h"
#include "CADaverClient/Workspace/TaskRegistry.h"
#include "Polyglot/Node.h"

#include <cstddef>

// Local client workspace owning user-specific Selection and Preferences independent of the shared Project document.
class Workspace
{
  public:
    Workspace();
    virtual ~Workspace();

    Selection&       getSelection();
    const Selection& getSelection() const;
    size_t           getSelectionRevision() const;

    Preferences&       getPreferences();
    const Preferences& getPreferences() const;
    size_t             getPreferencesRevision() const;

    TaskRegistry&       getTaskRegistry();
    const TaskRegistry& getTaskRegistry() const;

    Polyglot::Node toAPI() const;

  private:
    Selection    selection;
    Preferences  preferences;
    TaskRegistry taskRegistry;
};
