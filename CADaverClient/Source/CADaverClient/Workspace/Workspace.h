#pragma once

#include "Workspace/Preferences/Preferences.h"
#include "Workspace/Selection/Selection.h"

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
    void               markPreferencesDirty();

  private:
    Selection   selection;
    Preferences preferences;
    size_t      preferencesRevision = 0;
};
