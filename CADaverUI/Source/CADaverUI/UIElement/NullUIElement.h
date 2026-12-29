#pragma once

#include "CADaverClient/Execution/UndoStack.h"
#include "Core/Execution/GatedDatabase.h"
#include "UIElement/UIElement.h"
#include "Windows/Windows.h"

// Safe null-object fallback for unknown or missing UI elements.
class NullUIElement final : public UIElement
{
  public:
    NullUIElement();
    virtual ~NullUIElement();

    virtual std::string getType() const override;
    virtual std::string getDescription() const override;
    virtual bool        render() override;
    virtual void        click() override;

  private:
    static GatedDatabase dummyDatabase;
    static UndoStack     dummyUndoStack;
    static Windows       dummyWindows;
};
