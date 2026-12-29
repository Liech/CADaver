#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Windows/Window.h"

#include <string>

// Window for viewing, creating, and editing TextNoteAsset instances in the project.
class TextNoteEditWindow final : public Window
{
  public:
    TextNoteEditWindow();
    virtual ~TextNoteEditWindow();

    std::string getType() const override;
    std::string getDescription() const override;
    void        render() override;

    void setTarget(const CADacomb::GUID& targetNoteGuid);

  private:
    CADacomb::GUID currentNoteGuid;
    std::string    cachedText;
    std::string    cachedName;
    bool           needsSync = true;
};
